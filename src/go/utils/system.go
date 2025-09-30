package utils

import (
	"bufio"
	"fmt"
	"os"
	"runtime"
	"strconv"
	"strings"
	"syscall"
)

type SystemResources struct {
	TotalRAMMB        uint64 `json:"total_ram_mb"`
	AvailableRAMMB    uint64 `json:"available_ram_mb"`
	TotalStorageGB    uint64 `json:"total_storage_gb"`
	AvailableStorageGB uint64 `json:"available_storage_gb"`
	TotalCPUCores     uint32 `json:"total_cpu_cores"`
	AvailableCPUCores uint32 `json:"available_cpu_cores"`
}

func GetSystemResources() (*SystemResources, error) {
	totalRAM, availableRAM, err := getMemoryInfo()
	if err != nil {
		return nil, fmt.Errorf("failed to get memory info: %w", err)
	}

	totalStorage, availableStorage, err := getStorageInfo()
	if err != nil {
		return nil, fmt.Errorf("failed to get storage info: %w", err)
	}

	cpuCores := uint32(runtime.NumCPU())

	return &SystemResources{
		TotalRAMMB:        totalRAM,
		AvailableRAMMB:    availableRAM,
		TotalStorageGB:    totalStorage,
		AvailableStorageGB: availableStorage,
		TotalCPUCores:     cpuCores,
		AvailableCPUCores: cpuCores,
	}, nil
}

func getMemoryInfo() (uint64, uint64, error) {
	file, err := os.Open("/proc/meminfo")
	if err != nil {
		return 0, 0, err
	}
	defer file.Close()

	var totalRAM, availableRAM uint64
	scanner := bufio.NewScanner(file)

	for scanner.Scan() {
		line := scanner.Text()
		fields := strings.Fields(line)
		if len(fields) < 2 {
			continue
		}

		key := strings.TrimSuffix(fields[0], ":")
		valueStr := fields[1]
		value, err := strconv.ParseUint(valueStr, 10, 64)
		if err != nil {
			continue
		}

		switch key {
		case "MemTotal":
			totalRAM = value / 1024 // Convert KB to MB
		case "MemAvailable":
			availableRAM = value / 1024 // Convert KB to MB
		}
	}

	if err := scanner.Err(); err != nil {
		return 0, 0, err
	}

	return totalRAM, availableRAM, nil
}

func getStorageInfo() (uint64, uint64, error) {
	var stat syscall.Statfs_t
	err := syscall.Statfs("/", &stat)
	if err != nil {
		return 0, 0, err
	}

	// Calculate total and available space in GB
	totalBytes := stat.Blocks * uint64(stat.Bsize)
	availableBytes := stat.Bavail * uint64(stat.Bsize)

	totalGB := totalBytes / (1024 * 1024 * 1024)
	availableGB := availableBytes / (1024 * 1024 * 1024)

	return totalGB, availableGB, nil
}