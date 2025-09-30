# Usage Guide

## Getting Started

1. **Launch SpinUp VM**
   ```bash
   ./build/spinupavm
   ```

2. **Download a Linux Distribution**
   - Go to `Distros > Download Distro`
   - Select your preferred distribution
   - Wait for download completion

3. **Create a Virtual Machine**
   - Click `File > New VM` or use the toolbar
   - Configure VM settings:
     - Name: Give your VM a descriptive name
     - Distribution: Select downloaded distro
     - Resources: Allocate RAM, storage, and CPU cores
     - Install Mode: Choose GUI or CLI-only installation

4. **Manage VMs**
   - Start: Double-click VM or use Start button
   - Stop: Use Stop button in toolbar
   - Pause/Resume: Control VM execution
   - Delete: Remove VM and its disk image

## VM Configuration

### Minimum Requirements by Distribution

| Distribution | RAM (MB) | Storage (GB) | Notes |
|--------------|----------|--------------|-------|
| Ubuntu Desktop | 4096 | 25 | Full GNOME environment |
| Ubuntu Server | 1024 | 10 | Minimal CLI installation |
| Fedora Workstation | 2048 | 20 | GNOME desktop |
| Debian | 1024 | 10 | Netinstall image |
| Arch Linux | 1024 | 5 | Minimal base system |
| Alpine Linux | 512 | 2 | Ultra-lightweight |

### Installation Modes

- **GUI Mode**: Full desktop environment with graphical installer
- **CLI Mode**: Command-line only, suitable for servers

## Resource Management

The right panel shows real-time resource usage:
- **Memory**: RAM allocation across all VMs
- **Storage**: Disk space used by VM images
- **CPU**: Core allocation to running VMs

## Keyboard Shortcuts

- `Ctrl+N`: Create new VM
- `Delete`: Delete selected VM
- `F5`: Refresh VM list
- `Ctrl+Q`: Quit application

## Troubleshooting

### VM Won't Start
1. Check system virtualization support
2. Ensure QEMU/KVM is installed
3. Verify ISO file integrity
4. Check available system resources

### Download Fails
1. Verify internet connection
2. Check disk space for downloads
3. Retry with different mirror (if available)

### Performance Issues
1. Allocate sufficient RAM to VMs
2. Enable KVM acceleration
3. Close unnecessary applications
4. Use SSD storage for better performance