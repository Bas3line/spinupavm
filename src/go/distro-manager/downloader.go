package distro_manager

import (
	"crypto/md5"
	"crypto/sha256"
	"encoding/hex"
	"fmt"
	"io"
	"net/http"
	"os"
	"path/filepath"
	"sync"
	"time"

	"github.com/sirupsen/logrus"
)

type DownloadState int

const (
	NotStarted DownloadState = iota
	Downloading
	Verifying
	Completed
	Failed
	Cancelled
)

type DistroDownloader struct {
	activeDownloads map[string]*DownloadJob
	mutex           sync.RWMutex
	downloadDir     string
}

type DownloadJob struct {
	ID               string
	URL              string
	DestPath         string
	Checksum         string
	ChecksumType     string
	State            DownloadState
	Progress         float64
	DownloadedBytes  int64
	TotalBytes       int64
	Speed            float64
	StartTime        time.Time
	ErrorMessage     string
	cancel           chan bool
}

type ProgressCallback func(job *DownloadJob)

func NewDistroDownloader(downloadDir string) *DistroDownloader {
	if err := os.MkdirAll(downloadDir, 0755); err != nil {
		logrus.Errorf("Failed to create download directory: %v", err)
	}

	return &DistroDownloader{
		activeDownloads: make(map[string]*DownloadJob),
		downloadDir:     downloadDir,
	}
}

func (dd *DistroDownloader) StartDownload(id, url, checksum, checksumType string, progressCallback ProgressCallback) error {
	dd.mutex.Lock()
	defer dd.mutex.Unlock()

	if _, exists := dd.activeDownloads[id]; exists {
		return fmt.Errorf("download already in progress for %s", id)
	}

	filename := filepath.Base(url)
	destPath := filepath.Join(dd.downloadDir, filename)

	job := &DownloadJob{
		ID:           id,
		URL:          url,
		DestPath:     destPath,
		Checksum:     checksum,
		ChecksumType: checksumType,
		State:        NotStarted,
		StartTime:    time.Now(),
		cancel:       make(chan bool, 1),
	}

	dd.activeDownloads[id] = job

	go dd.downloadFile(job, progressCallback)
	return nil
}

func (dd *DistroDownloader) CancelDownload(id string) error {
	dd.mutex.Lock()
	defer dd.mutex.Unlock()

	job, exists := dd.activeDownloads[id]
	if !exists {
		return fmt.Errorf("no active download found for %s", id)
	}

	job.State = Cancelled
	close(job.cancel)
	delete(dd.activeDownloads, id)

	if _, err := os.Stat(job.DestPath); err == nil {
		os.Remove(job.DestPath)
	}

	return nil
}

func (dd *DistroDownloader) GetProgress(id string) (*DownloadJob, error) {
	dd.mutex.RLock()
	defer dd.mutex.RUnlock()

	job, exists := dd.activeDownloads[id]
	if !exists {
		return nil, fmt.Errorf("no download found for %s", id)
	}

	return job, nil
}

func (dd *DistroDownloader) downloadFile(job *DownloadJob, progressCallback ProgressCallback) {
	defer func() {
		dd.mutex.Lock()
		delete(dd.activeDownloads, job.ID)
		dd.mutex.Unlock()
	}()

	job.State = Downloading
	if progressCallback != nil {
		progressCallback(job)
	}

	// Create HTTP request
	req, err := http.NewRequest("GET", job.URL, nil)
	if err != nil {
		job.State = Failed
		job.ErrorMessage = fmt.Sprintf("Failed to create request: %v", err)
		if progressCallback != nil {
			progressCallback(job)
		}
		return
	}

	client := &http.Client{
		Timeout: 30 * time.Minute,
	}

	resp, err := client.Do(req)
	if err != nil {
		job.State = Failed
		job.ErrorMessage = fmt.Sprintf("Failed to start download: %v", err)
		if progressCallback != nil {
			progressCallback(job)
		}
		return
	}
	defer resp.Body.Close()

	if resp.StatusCode != http.StatusOK {
		job.State = Failed
		job.ErrorMessage = fmt.Sprintf("HTTP error: %d %s", resp.StatusCode, resp.Status)
		if progressCallback != nil {
			progressCallback(job)
		}
		return
	}

	job.TotalBytes = resp.ContentLength

	// Create destination file
	file, err := os.Create(job.DestPath)
	if err != nil {
		job.State = Failed
		job.ErrorMessage = fmt.Sprintf("Failed to create file: %v", err)
		if progressCallback != nil {
			progressCallback(job)
		}
		return
	}
	defer file.Close()

	buffer := make([]byte, 32*1024)
	lastUpdate := time.Now()

	for {
		select {
		case <-job.cancel:
			job.State = Cancelled
			if progressCallback != nil {
				progressCallback(job)
			}
			return
		default:
			n, err := resp.Body.Read(buffer)
			if n > 0 {
				if _, writeErr := file.Write(buffer[:n]); writeErr != nil {
					job.State = Failed
					job.ErrorMessage = fmt.Sprintf("Failed to write to file: %v", writeErr)
					if progressCallback != nil {
						progressCallback(job)
					}
					return
				}

				job.DownloadedBytes += int64(n)

				now := time.Now()
				if now.Sub(lastUpdate) >= time.Second {
					if job.TotalBytes > 0 {
						job.Progress = float64(job.DownloadedBytes) / float64(job.TotalBytes) * 100
					}

					elapsed := now.Sub(job.StartTime).Seconds()
					if elapsed > 0 {
						job.Speed = float64(job.DownloadedBytes) / elapsed
					}

					lastUpdate = now
					if progressCallback != nil {
						progressCallback(job)
					}
				}
			}

			if err != nil {
				if err == io.EOF {
					break
				}
				job.State = Failed
				job.ErrorMessage = fmt.Sprintf("Download error: %v", err)
				if progressCallback != nil {
					progressCallback(job)
				}
				return
			}
		}
	}

	if job.Checksum != "" {
		job.State = Verifying
		if progressCallback != nil {
			progressCallback(job)
		}

		if !dd.verifyChecksum(job.DestPath, job.Checksum, job.ChecksumType) {
			job.State = Failed
			job.ErrorMessage = "Checksum verification failed"
			os.Remove(job.DestPath)
			if progressCallback != nil {
				progressCallback(job)
			}
			return
		}
	}

	job.State = Completed
	job.Progress = 100.0
	if progressCallback != nil {
		progressCallback(job)
	}

	logrus.Infof("Download completed successfully: %s", job.DestPath)
}

func (dd *DistroDownloader) verifyChecksum(filePath, expectedChecksum, checksumType string) bool {
	file, err := os.Open(filePath)
	if err != nil {
		logrus.Errorf("Failed to open file for checksum verification: %v", err)
		return false
	}
	defer file.Close()

	var hasher io.Writer

	switch checksumType {
	case "sha256":
		h := sha256.New()
		hasher = h
		defer func() {
			calculatedChecksum := hex.EncodeToString(h.Sum(nil))
			if calculatedChecksum != expectedChecksum {
				logrus.Errorf("SHA256 checksum mismatch. Expected: %s, Got: %s", expectedChecksum, calculatedChecksum)
			}
		}()
	case "md5":
		h := md5.New()
		hasher = h
		defer func() {
			calculatedChecksum := hex.EncodeToString(h.Sum(nil))
			if calculatedChecksum != expectedChecksum {
				logrus.Errorf("MD5 checksum mismatch. Expected: %s, Got: %s", expectedChecksum, calculatedChecksum)
			}
		}()
	default:
		logrus.Warnf("Unsupported checksum type: %s", checksumType)
		return true
	}

	if _, err := io.Copy(hasher, file); err != nil {
		logrus.Errorf("Failed to calculate checksum: %v", err)
		return false
	}

	return true
}

func (job *DownloadJob) GetEstimatedTimeRemaining() string {
	if job.Speed <= 0 || job.TotalBytes <= 0 {
		return "Unknown"
	}

	remaining := job.TotalBytes - job.DownloadedBytes
	seconds := float64(remaining) / job.Speed

	if seconds < 60 {
		return fmt.Sprintf("%.0fs", seconds)
	} else if seconds < 3600 {
		return fmt.Sprintf("%.0fm %.0fs", seconds/60, seconds-float64(int(seconds/60)*60))
	} else {
		hours := int(seconds / 3600)
		minutes := int((seconds - float64(hours*3600)) / 60)
		return fmt.Sprintf("%dh %dm", hours, minutes)
	}
}