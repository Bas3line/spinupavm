#!/bin/bash

echo "=== Testing Resource Detection ==="
echo

echo "Reading /proc/meminfo directly:"
grep -E "MemTotal|MemAvailable" /proc/meminfo

echo
echo "Converted to MB:"
echo "Total RAM: $(grep MemTotal /proc/meminfo | awk '{print int($2/1024) " MB"}')"
echo "Available RAM: $(grep MemAvailable /proc/meminfo | awk '{print int($2/1024) " MB"}')"

echo
echo "=== Starting Application ==="
./build/spinupavm