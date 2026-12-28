#!/usr/bin/env bash
# Usage: ./debug_server.sh <project>
# Starts a GDB server on :3333. Uses OpenOCD if an ST-Link is on USB,
# otherwise QEMU. .vscode/tasks.json waits for the "ready" lines.
set -u
project=${1:?usage: debug_server.sh <project>}
elf="$project/bin/$project.elf"
[ -f "$elf" ] || { echo "error: $elf not found"; exit 1; }

# A server left over from a crashed session would still hold port 3333.
pkill -x openocd; pkill -x qemu-system-arm; sleep 0.2

# ST-Link USB IDs: V2, V2-1 and V3 variants (Nucleo-G474RE is a V3E, 374e)
if lsusb | grep -qiE 'ID 0483:(3748|374b|3752|374d|374e|374f|3753|3754|3757)'; then
  echo "=== ST-Link found: debugging on the REAL BOARD ==="
  # OpenOCD prints "Listening on port 3333 for gdb connections" when ready.
  exec openocd -f interface/stlink.cfg -f target/stm32g4x.cfg
fi

echo "=== No ST-Link found: debugging in QEMU (netduinoplus2) ==="
qemu-system-arm -M netduinoplus2 -nographic -S -gdb tcp::3333 -kernel "$elf" &
pid=$!
sleep 1
kill -0 "$pid" 2>/dev/null || { echo "error: QEMU failed to start"; exit 1; }
echo "QEMU ready"
wait "$pid"