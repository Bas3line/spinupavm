package storage

import (
	"fmt"
	"os"
	"path/filepath"
	"sync"

	"github.com/shirou/gopsutil/v3/disk"
	"github.com/sirupsen/logrus"
)

type StorageManager struct {
	storageDir string
	mutex      sync.RWMutex
	allocations map[string]uint64
}

type StorageInfo struct {
	TotalGB     uint64 `json:"total_gb"`
	UsedGB      uint64 `json:"used_gb"`
	AvailableGB uint64 `json:"available_gb"`
	Path        string `json:"path"`
}

func NewStorageManager(storageDir string) *StorageManager {
	if err := os.MkdirAll(storageDir, 0755); err != nil {
		logrus.Errorf("Failed to create storage directory: %v", err)
	}

	return &StorageManager{
		storageDir:  storageDir,
		allocations: make(map[string]uint64),
	}
}

func (sm *StorageManager) GetStorageInfo() (*StorageInfo, error) {
	usage, err := disk.Usage(sm.storageDir)
	if err != nil {
		return nil, fmt.Errorf("failed to get disk usage: %v", err)
	}

	return &StorageInfo{
		TotalGB:     usage.Total / (1024 * 1024 * 1024),
		UsedGB:      usage.Used / (1024 * 1024 * 1024),
		AvailableGB: usage.Free / (1024 * 1024 * 1024),
		Path:        sm.storageDir,
	}, nil
}

func (sm *StorageManager) AllocateStorage(vmID string, sizeGB uint64) error {
	sm.mutex.Lock()
	defer sm.mutex.Unlock()

	info, err := sm.GetStorageInfo()
	if err != nil {
		return err
	}

	totalAllocated := sm.getTotalAllocated()
	if totalAllocated+sizeGB > info.AvailableGB {
		return fmt.Errorf("insufficient storage space: requested %d GB, available %d GB",
			sizeGB, info.AvailableGB-totalAllocated)
	}

	sm.allocations[vmID] = sizeGB
	logrus.Infof("Allocated %d GB storage for VM %s", sizeGB, vmID)
	return nil
}

func (sm *StorageManager) DeallocateStorage(vmID string) error {
	sm.mutex.Lock()
	defer sm.mutex.Unlock()

	if _, exists := sm.allocations[vmID]; !exists {
		return fmt.Errorf("no storage allocation found for VM %s", vmID)
	}

	delete(sm.allocations, vmID)
	logrus.Infof("Deallocated storage for VM %s", vmID)
	return nil
}

func (sm *StorageManager) GetVMDiskPath(vmID string) string {
	return filepath.Join(sm.storageDir, vmID+".qcow2")
}

func (sm *StorageManager) CreateVMDisk(vmID string, sizeGB uint64) error {
	diskPath := sm.GetVMDiskPath(vmID)

	if err := sm.AllocateStorage(vmID, sizeGB); err != nil {
		return err
	}

	if _, err := os.Stat(diskPath); err == nil {
		return fmt.Errorf("disk already exists: %s", diskPath)
	}

	logrus.Infof("Creating disk for VM %s: %s (%d GB)", vmID, diskPath, sizeGB)
	return nil
}

func (sm *StorageManager) DeleteVMDisk(vmID string) error {
	diskPath := sm.GetVMDiskPath(vmID)

	if err := os.Remove(diskPath); err != nil && !os.IsNotExist(err) {
		return fmt.Errorf("failed to delete disk: %v", err)
	}

	sm.DeallocateStorage(vmID)
	logrus.Infof("Deleted disk for VM %s: %s", vmID, diskPath)
	return nil
}

func (sm *StorageManager) ListVMDisks() ([]string, error) {
	files, err := filepath.Glob(filepath.Join(sm.storageDir, "*.qcow2"))
	if err != nil {
		return nil, fmt.Errorf("failed to list VM disks: %v", err)
	}

	var vmIDs []string
	for _, file := range files {
		base := filepath.Base(file)
		vmID := base[:len(base)-6]
		vmIDs = append(vmIDs, vmID)
	}

	return vmIDs, nil
}

func (sm *StorageManager) GetDiskSize(vmID string) (uint64, error) {
	diskPath := sm.GetVMDiskPath(vmID)

	info, err := os.Stat(diskPath)
	if err != nil {
		return 0, fmt.Errorf("failed to get disk info: %v", err)
	}

	return uint64(info.Size()) / (1024 * 1024 * 1024), nil
}

func (sm *StorageManager) getTotalAllocated() uint64 {
	var total uint64
	for _, size := range sm.allocations {
		total += size
	}
	return total
}

func (sm *StorageManager) GetAllocatedStorage() map[string]uint64 {
	sm.mutex.RLock()
	defer sm.mutex.RUnlock()

	result := make(map[string]uint64)
	for vmID, size := range sm.allocations {
		result[vmID] = size
	}
	return result
}

func (sm *StorageManager) CleanupOrphanedDisks() error {
	files, err := filepath.Glob(filepath.Join(sm.storageDir, "*.qcow2"))
	if err != nil {
		return fmt.Errorf("failed to list disk files: %v", err)
	}

	for _, file := range files {
		base := filepath.Base(file)
		vmID := base[:len(base)-6]

		if _, exists := sm.allocations[vmID]; !exists {
			logrus.Warnf("Found orphaned disk: %s, removing...", file)
			if err := os.Remove(file); err != nil {
				logrus.Errorf("Failed to remove orphaned disk %s: %v", file, err)
			}
		}
	}

	return nil
}