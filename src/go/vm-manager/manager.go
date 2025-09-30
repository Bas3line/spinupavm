package vm_manager

import (
	"fmt"
	"os"
	"os/exec"
	"path/filepath"
	"sync"
	"time"

	"github.com/google/uuid"
	"github.com/sirupsen/logrus"
)

type VMState int

const (
	Stopped VMState = iota
	Running
	Paused
	Creating
	Deleting
	Error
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

type InstallMode int

const (
	GUI InstallMode = iota
	CLIOnly
)

type VMConfig struct {
	ID                string      `json:"id"`
	Name              string      `json:"name"`
	Distro            DistroType  `json:"distro"`
	Mode              InstallMode `json:"mode"`
	RAMMB             uint64      `json:"ram_mb"`
	StorageGB         uint64      `json:"storage_gb"`
	CPUCores          uint32      `json:"cpu_cores"`
	ISOPath           string      `json:"iso_path"`
	DiskPath          string      `json:"disk_path"`
	NetworkInterfaces []string    `json:"network_interfaces"`
}

type VMInstance struct {
	Config    VMConfig `json:"config"`
	State     VMState  `json:"state"`
	PID       int      `json:"pid"`
	StartTime time.Time `json:"start_time"`
	cmd       *exec.Cmd
}

type Manager struct {
	instances map[string]*VMInstance
	mutex     sync.RWMutex
	vmDir     string
}

func NewManager(vmDir string) *Manager {
	if err := os.MkdirAll(vmDir, 0755); err != nil {
		logrus.Errorf("Failed to create VM directory: %v", err)
	}

	return &Manager{
		instances: make(map[string]*VMInstance),
		vmDir:     vmDir,
	}
}

func (m *Manager) CreateVM(config VMConfig) (string, error) {
	m.mutex.Lock()
	defer m.mutex.Unlock()

	if config.ID == "" {
		config.ID = uuid.New().String()
	}

	if config.DiskPath == "" {
		config.DiskPath = filepath.Join(m.vmDir, config.ID+".qcow2")
	}

	if err := m.createDiskImage(config.DiskPath, config.StorageGB); err != nil {
		return "", fmt.Errorf("failed to create disk image: %v", err)
	}

	instance := &VMInstance{
		Config: config,
		State:  Stopped,
	}

	m.instances[config.ID] = instance
	logrus.Infof("Created VM: %s (%s)", config.Name, config.ID)

	return config.ID, nil
}

func (m *Manager) DeleteVM(vmID string) error {
	m.mutex.Lock()
	defer m.mutex.Unlock()

	instance, exists := m.instances[vmID]
	if !exists {
		return fmt.Errorf("VM not found: %s", vmID)
	}

	if instance.State == Running {
		if err := m.stopVMInternal(instance); err != nil {
			return fmt.Errorf("failed to stop VM before deletion: %v", err)
		}
	}

	if err := os.Remove(instance.Config.DiskPath); err != nil && !os.IsNotExist(err) {
		logrus.Warnf("Failed to remove disk image: %v", err)
	}

	delete(m.instances, vmID)
	logrus.Infof("Deleted VM: %s", vmID)

	return nil
}

func (m *Manager) StartVM(vmID string) error {
	m.mutex.Lock()
	defer m.mutex.Unlock()

	instance, exists := m.instances[vmID]
	if !exists {
		return fmt.Errorf("VM not found: %s", vmID)
	}

	if instance.State != Stopped {
		return fmt.Errorf("VM is not in stopped state: %s", instance.State)
	}

	cmd := m.buildQemuCommand(instance.Config)
	if err := cmd.Start(); err != nil {
		return fmt.Errorf("failed to start VM: %v", err)
	}

	instance.cmd = cmd
	instance.PID = cmd.Process.Pid
	instance.State = Running
	instance.StartTime = time.Now()

	go m.monitorVM(instance)

	logrus.Infof("Started VM: %s (PID: %d)", vmID, instance.PID)
	return nil
}

func (m *Manager) StopVM(vmID string) error {
	m.mutex.Lock()
	defer m.mutex.Unlock()

	instance, exists := m.instances[vmID]
	if !exists {
		return fmt.Errorf("VM not found: %s", vmID)
	}

	return m.stopVMInternal(instance)
}

func (m *Manager) stopVMInternal(instance *VMInstance) error {
	if instance.State != Running && instance.State != Paused {
		return fmt.Errorf("VM is not running: %s", instance.State)
	}

	if instance.cmd != nil && instance.cmd.Process != nil {
		if err := instance.cmd.Process.Signal(os.Interrupt); err != nil {
			instance.cmd.Process.Kill()
		}
		instance.cmd.Wait()
	}

	instance.State = Stopped
	instance.PID = 0
	instance.cmd = nil

	logrus.Infof("Stopped VM: %s", instance.Config.ID)
	return nil
}

func (m *Manager) PauseVM(vmID string) error {
	m.mutex.Lock()
	defer m.mutex.Unlock()

	instance, exists := m.instances[vmID]
	if !exists {
		return fmt.Errorf("VM not found: %s", vmID)
	}

	if instance.State != Running {
		return fmt.Errorf("VM is not running")
	}

	instance.State = Paused
	logrus.Infof("Paused VM: %s", vmID)
	return nil
}

func (m *Manager) ResumeVM(vmID string) error {
	m.mutex.Lock()
	defer m.mutex.Unlock()

	instance, exists := m.instances[vmID]
	if !exists {
		return fmt.Errorf("VM not found: %s", vmID)
	}

	if instance.State != Paused {
		return fmt.Errorf("VM is not paused")
	}

	instance.State = Running
	logrus.Infof("Resumed VM: %s", vmID)
	return nil
}

func (m *Manager) GetVM(vmID string) (*VMInstance, error) {
	m.mutex.RLock()
	defer m.mutex.RUnlock()

	instance, exists := m.instances[vmID]
	if !exists {
		return nil, fmt.Errorf("VM not found: %s", vmID)
	}

	return instance, nil
}

func (m *Manager) ListVMs() []*VMInstance {
	m.mutex.RLock()
	defer m.mutex.RUnlock()

	instances := make([]*VMInstance, 0, len(m.instances))
	for _, instance := range m.instances {
		instances = append(instances, instance)
	}

	return instances
}

func (m *Manager) createDiskImage(diskPath string, sizeGB uint64) error {
	cmd := exec.Command("qemu-img", "create", "-f", "qcow2", diskPath, fmt.Sprintf("%dG", sizeGB))
	return cmd.Run()
}

func (m *Manager) buildQemuCommand(config VMConfig) *exec.Cmd {
	args := []string{
		"-name", config.Name,
		"-m", fmt.Sprintf("%d", config.RAMMB),
		"-smp", fmt.Sprintf("%d", config.CPUCores),
		"-drive", fmt.Sprintf("file=%s,format=qcow2", config.DiskPath),
		"-netdev", "user,id=net0",
		"-device", "virtio-net-pci,netdev=net0",
		"-enable-kvm",
		"-cpu", "host",
	}

	if config.ISOPath != "" {
		args = append(args, "-cdrom", config.ISOPath, "-boot", "d")
	}

	if config.Mode == CLIOnly {
		args = append(args, "-nographic")
	} else {
		args = append(args, "-display", "gtk")
	}

	return exec.Command("qemu-system-x86_64", args...)
}

func (m *Manager) monitorVM(instance *VMInstance) {
	if instance.cmd == nil {
		return
	}

	err := instance.cmd.Wait()

	m.mutex.Lock()
	defer m.mutex.Unlock()

	if err != nil {
		logrus.Errorf("VM %s exited with error: %v", instance.Config.ID, err)
		instance.State = Error
	} else {
		instance.State = Stopped
	}

	instance.PID = 0
	instance.cmd = nil
	logrus.Infof("VM %s stopped", instance.Config.ID)
}