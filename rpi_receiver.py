#!/usr/bin/env python3
"""
RPi receiver — proyecto base MPU6050
Escucha paquetes UDP del ESP32 y los imprime en tiempo real.
Ejecutar: python3 rpi_receiver.py
"""

import socket
import json
import time

UDP_IP   = "0.0.0.0"   # escucha en todas las interfaces
UDP_PORT = 5005
TIMEOUT  = 5.0          # segundos sin paquete antes de avisar

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.bind((UDP_IP, UDP_PORT))
sock.settimeout(TIMEOUT)

print(f"[UDP] Escuchando en puerto {UDP_PORT}...")

last_t    = None
count     = 0
t_start   = time.time()

try:
    while True:
        try:
            data, addr = sock.recvfrom(256)
        except socket.timeout:
            print("[WARN] Sin paquetes por {:.0f}s — ¿ESP32 conectado?".format(TIMEOUT))
            continue

        try:
            pkt = json.loads(data.decode())
        except json.JSONDecodeError:
            print(f"[ERR] Paquete inválido: {data}")
            continue

        count += 1
        t_ms   = pkt.get("t", 0)

        # Calcular frecuencia real cada 200 paquetes
        if count % 200 == 0:
            elapsed = time.time() - t_start
            freq    = count / elapsed
            print(f"[STAT] {count} paquetes | {freq:.1f} Hz")

        # Imprimir cada paquete (descomenta para debug completo)
        print(
            f"t={t_ms:6d}ms | "
            f"ax={pkt['ax']:+.3f}g  ay={pkt['ay']:+.3f}g  az={pkt['az']:+.3f}g | "
            f"gx={pkt['gx']:+7.2f}°/s  gy={pkt['gy']:+7.2f}°/s  gz={pkt['gz']:+7.2f}°/s"
        )

except KeyboardInterrupt:
    print(f"\n[OK] Detenido. Total paquetes recibidos: {count}")
finally:
    sock.close()
