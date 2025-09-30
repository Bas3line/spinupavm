# Build Configuration

## Prerequisites

### Ubuntu/Debian
```bash
sudo apt update
sudo apt install -y build-essential cmake qt6-base-dev qt6-tools-dev libqt6network6 qemu-kvm libvirt-daemon-system libvirt-clients bridge-utils virt-manager
```

### Fedora/CentOS
```bash
sudo dnf install -y gcc-c++ cmake qt6-qtbase-devel qt6-qttools-devel qemu-kvm libvirt libvirt-daemon-kvm
```

### Go Dependencies
```bash
cd /path/to/spinupavm
go mod tidy
```

## Building

### Quick Build
```bash
./scripts/build.sh
```

### Manual Build
```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

### Debug Build
```bash
mkdir build-debug && cd build-debug
cmake .. -DCMAKE_BUILD_TYPE=Debug
make -j$(nproc)
```

## Runtime Requirements

- QEMU/KVM virtualization
- libvirt daemon running
- User in `libvirt` and `kvm` groups
- At least 4GB RAM and 50GB disk space