#!/bin/bash

echo "=== System Resource Check ==="
echo

echo "Memory Info:"
echo "Total RAM: $(grep MemTotal /proc/meminfo | awk '{print $2/1024 " MB"}')"
echo "Available RAM: $(grep MemAvailable /proc/meminfo | awk '{print $2/1024 " MB"}')"
echo

echo "Storage Info:"
df -h / | tail -n 1 | awk '{print "Root filesystem: " $2 " total, " $4 " available"}'
echo

echo "CPU Info:"
echo "CPU cores: $(nproc)"
echo

echo "=== SpinUp VM Test ==="
echo "Testing if SpinUp VM can access system resources..."
echo

# Test if the application can read /proc/meminfo
if [ -r /proc/meminfo ]; then
    echo "✓ Can read /proc/meminfo"
else
    echo "✗ Cannot read /proc/meminfo"
fi

# Test if QEMU is available
if command -v qemu-system-x86_64 &> /dev/null; then
    echo "✓ QEMU is installed"
    qemu-system-x86_64 --version | head -n 1
else
    echo "✗ QEMU is not installed"
    echo "  Install with: sudo pacman -S qemu-full"
fi

# Test if KVM is available
if [ -r /dev/kvm ]; then
    echo "✓ KVM is available"
else
    echo "✗ KVM is not available"
    echo "  Enable with: sudo modprobe kvm kvm_intel"
fi

echo
echo "Starting SpinUp VM..."