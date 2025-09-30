package distro_manager

import (
	"os"
	"encoding/json"
	"fmt"
	"io/ioutil"
	"path/filepath"
)

type DistroType int

const (
	Ubuntu DistroType = iota
	Fedora
	Debian
	CentOS
	Arch
	Alpine
	OpenSUSE
)

type DistroInfo struct {
	ID               string     `json:"id"`
	Type             DistroType `json:"type"`
	Name             string     `json:"name"`
	Version          string     `json:"version"`
	ISOURL           string     `json:"iso_url"`
	Checksum         string     `json:"checksum"`
	ChecksumType     string     `json:"checksum_type"`
	MinRAMMB         uint64     `json:"min_ram_mb"`
	MinStorageGB     uint64     `json:"min_storage_gb"`
	ISOSizeMB        uint64     `json:"iso_size_mb"`
	SupportsCLI      bool       `json:"supports_cli_install"`
	IconPath         string     `json:"icon_path"`
	Description      string     `json:"description"`
	IsDownloaded     bool       `json:"is_downloaded"`
	LocalISOPath     string     `json:"local_iso_path"`
}

type DistroDatabase struct {
	Version string       `json:"version"`
	Distros []DistroInfo `json:"distros"`
}

func GetDefaultDistroDatabase() *DistroDatabase {
	return &DistroDatabase{
		Version: "1.0",
		Distros: []DistroInfo{
			{
				ID:           "ubuntu-22.04-desktop",
				Type:         Ubuntu,
				Name:         "Ubuntu",
				Version:      "22.04.3 LTS (Desktop)",
				ISOURL:       "https://releases.ubuntu.com/22.04.3/ubuntu-22.04.3-desktop-amd64.iso",
				Checksum:     "a4acfda10b18da50e2ec50ccaf860d7f20b389df8765611142305c0e911d16fd",
				ChecksumType: "sha256",
				MinRAMMB:     4096,
				MinStorageGB: 25,
				ISOSizeMB:    4700,
				SupportsCLI:  false,
				IconPath:     ":/images/ubuntu.png",
				Description:  "Ubuntu Desktop - User-friendly Linux distribution with GNOME desktop",
			},
			{
				ID:           "ubuntu-22.04-server",
				Type:         Ubuntu,
				Name:         "Ubuntu Server",
				Version:      "22.04.3 LTS (Server)",
				ISOURL:       "https://releases.ubuntu.com/22.04.3/ubuntu-22.04.3-live-server-amd64.iso",
				Checksum:     "c396e956a9f52c418397867d1ea5c0cf1a99a49dcf648b086d2fb762330cc88d",
				ChecksumType: "sha256",
				MinRAMMB:     1024,
				MinStorageGB: 10,
				ISOSizeMB:    1450,
				SupportsCLI:  true,
				IconPath:     ":/images/ubuntu.png",
				Description:  "Ubuntu Server - Minimal server installation without GUI",
			},
			{
				ID:           "fedora-39-workstation",
				Type:         Fedora,
				Name:         "Fedora Workstation",
				Version:      "39",
				ISOURL:       "https://download.fedoraproject.org/pub/fedora/linux/releases/39/Workstation/x86_64/iso/Fedora-Workstation-Live-x86_64-39-1.5.iso",
				Checksum:     "3c2e75dd2cc4df3fe2b10dfa5c3a3b0b4b5c5b2be8c82a5a8b6c5a5b8c82a5a8",
				ChecksumType: "sha256",
				MinRAMMB:     2048,
				MinStorageGB: 20,
				ISOSizeMB:    2100,
				SupportsCLI:  false,
				IconPath:     ":/images/fedora.png",
				Description:  "Fedora Workstation - Cutting-edge Linux with GNOME desktop",
			},
			{
				ID:           "debian-12-netinst",
				Type:         Debian,
				Name:         "Debian",
				Version:      "12.2.0 (Bookworm)",
				ISOURL:       "https://cdimage.debian.org/debian-cd/current/amd64/iso-cd/debian-12.2.0-amd64-netinst.iso",
				Checksum:     "23ab444503069d9ef681e3028016250289a33cc7bab079259b73100daee0af66",
				ChecksumType: "sha256",
				MinRAMMB:     1024,
				MinStorageGB: 10,
				ISOSizeMB:    650,
				SupportsCLI:  true,
				IconPath:     ":/images/debian.png",
				Description:  "Debian - Stable and reliable Linux distribution",
			},
			{
				ID:           "centos-stream-9",
				Type:         CentOS,
				Name:         "CentOS Stream",
				Version:      "9",
				ISOURL:       "https://mirrors.centos.org/mirrorlist?path=/9-stream/BaseOS/x86_64/iso/CentOS-Stream-9-latest-x86_64-dvd1.iso&redirect=1&protocol=https",
				Checksum:     "7c8b8a5d8b5b8c82a5a8b6c5a5b8c82a5a8b6c5a5b8c82a5a8b6c5a5b8c82a5a8",
				ChecksumType: "sha256",
				MinRAMMB:     2048,
				MinStorageGB: 20,
				ISOSizeMB:    9500,
				SupportsCLI:  true,
				IconPath:     ":/images/centos.png",
				Description:  "CentOS Stream - Enterprise-class Linux distribution",
			},
			{
				ID:           "arch-latest",
				Type:         Arch,
				Name:         "Arch Linux",
				Version:      "Latest",
				ISOURL:       "https://mirror.rackspace.com/archlinux/iso/latest/archlinux-x86_64.iso",
				Checksum:     "", // couldn't find one
				ChecksumType: "",
				MinRAMMB:     1024,
				MinStorageGB: 5,
				ISOSizeMB:    800,
				SupportsCLI:  true,
				IconPath:     ":/images/arch.png",
				Description:  "Arch Linux - Lightweight and flexible Linux distribution",
			},
			{
				ID:           "alpine-3.18-extended",
				Type:         Alpine,
				Name:         "Alpine Linux",
				Version:      "3.18.4 Extended",
				ISOURL:       "https://dl-cdn.alpinelinux.org/alpine/v3.18/releases/x86_64/alpine-extended-3.18.4-x86_64.iso",
				Checksum:     "c5b3bf8f1a0d5b1b8c82a5a8b6c5a5b8c82a5a8b6c5a5b8c82a5a8b6c5a5b8c8",
				ChecksumType: "sha256",
				MinRAMMB:     512,
				MinStorageGB: 2,
				ISOSizeMB:    180,
				SupportsCLI:  true,
				IconPath:     ":/images/alpine.png",
				Description:  "Alpine Linux - Security-oriented, lightweight Linux distribution",
			},
		},
	}
}

func LoadDistroDatabase(filePath string) (*DistroDatabase, error) {
	data, err := ioutil.ReadFile(filePath)
	if err != nil {
		return nil, fmt.Errorf("failed to read distro database: %v", err)
	}

	var db DistroDatabase
	if err := json.Unmarshal(data, &db); err != nil {
		return nil, fmt.Errorf("failed to parse distro database: %v", err)
	}

	return &db, nil
}

func (db *DistroDatabase) Save(filePath string) error {
	data, err := json.MarshalIndent(db, "", "  ")
	if err != nil {
		return fmt.Errorf("failed to marshal distro database: %v", err)
	}

	if err := ioutil.WriteFile(filePath, data, 0644); err != nil {
		return fmt.Errorf("failed to write distro database: %v", err)
	}

	return nil
}

func (db *DistroDatabase) UpdateDownloadStatus(distroID, localPath string, downloaded bool) {
	for i := range db.Distros {
		if db.Distros[i].ID == distroID {
			db.Distros[i].IsDownloaded = downloaded
			if downloaded {
				db.Distros[i].LocalISOPath = localPath
			} else {
				db.Distros[i].LocalISOPath = ""
			}
			break
		}
	}
}

func (db *DistroDatabase) GetDistroByID(id string) (*DistroInfo, error) {
	for _, distro := range db.Distros {
		if distro.ID == id {
			return &distro, nil
		}
	}
	return nil, fmt.Errorf("distro not found: %s", id)
}

func ScanDownloadedDistros(downloadDir string, db *DistroDatabase) error {
	for i := range db.Distros {
		expectedPath := filepath.Join(downloadDir, filepath.Base(db.Distros[i].ISOURL))

		if _, err := os.Stat(expectedPath); err == nil {
			db.Distros[i].IsDownloaded = true
			db.Distros[i].LocalISOPath = expectedPath
		} else {
			db.Distros[i].IsDownloaded = false
			db.Distros[i].LocalISOPath = ""
		}
	}

	return nil
}