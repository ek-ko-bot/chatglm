#!/usr/bin/env python3
"""
GEC6818 Voice Assistant — PC Test Client
=========================================
Simulates the embedded board client to test the full pipeline:

    WAV file → [VoiceRequest] → Server → iFlytek ASR → DeepSeek AI → [Response]

Protocol: 4-byte big-endian length prefix + JSON payload (TCP)

Usage:
    # Full pipeline test (ASR + AI)
    python3 test_client.py --host 127.0.0.1 --port 1234 --wav test.wav --ask "这是什么"

    # Voice recognition only
    python3 test_client.py --host 127.0.0.1 --port 1234 --wav test.wav

    # Chat only
    python3 test_client.py --host 127.0.0.1 --port 1234 --ask "你好"

    # Generate a test WAV (sine tone)
    python3 test_client.py --gen-tone test.wav
"""

import argparse
import base64
import json
import socket
import struct
import sys
import time
import uuid
import wave


def pack_message(obj: dict) -> bytes:
    """4-byte big-endian length prefix + JSON payload."""
    payload = json.dumps(obj, ensure_ascii=False).encode("utf-8")
    return struct.pack(">I", len(payload)) + payload


def recv_message(sock: socket.socket, timeout: float = 30.0) -> dict | None:
    """Read one framed message from the socket."""
    sock.settimeout(timeout)

    # Read 4-byte length prefix
    raw = b""
    while len(raw) < 4:
        chunk = sock.recv(4 - len(raw))
        if not chunk:
            return None
        raw += chunk
    length = struct.unpack(">I", raw)[0]

    # Read payload
    raw = b""
    while len(raw) < length:
        chunk = sock.recv(length - len(raw))
        if not chunk:
            return None
        raw += chunk

    return json.loads(raw.decode("utf-8"))


def send_voice_request(sock: socket.socket, wav_path: str) -> dict | None:
    """Send VoiceRequest with WAV audio data, return VoiceResponse."""
    print(f"\n{'='*60}")
    print(f"[1/2] Voice Request — sending WAV: {wav_path}")

    with open(wav_path, "rb") as f:
        wav_data = f.read()

    # Validate WAV header
    if wav_data[:4] != b"RIFF":
        print("  [!] Warning: file does not look like a valid WAV")

    # Read WAV params
    with wave.open(wav_path, "rb") as wf:
        channels, sample_width, rate, frames = wf.getparams()[:4]
        duration = frames / rate if rate > 0 else 0
        print(f"  Format: {rate}Hz, {channels}ch, {sample_width*8}bit, {duration:.1f}s")
        print(f"  Size:   {len(wav_data)} bytes ({len(wav_data)/1024:.1f} KB)")

    msg = {
        "type": "VoiceRequest",
        "request_id": str(uuid.uuid4()),
        "audio_data": base64.b64encode(wav_data).decode("ascii"),
        "audio_format": "wav",
        "sample_rate": rate,
        "channels": channels,
        "bit_depth": sample_width * 8,
    }

    print(f"  Sending...")
    t0 = time.time()
    sock.sendall(pack_message(msg))

    resp = recv_message(sock, timeout=60.0)
    elapsed = time.time() - t0
    print(f"  Response in {elapsed:.1f}s")

    if resp is None:
        print("  [FAIL] No response (timeout)")
        return None

    success = resp.get("success", False)
    text = resp.get("recognized_text", "")
    error = resp.get("error_message", "")

    if success:
        print(f"  [OK] Recognized: \"{text}\"")
    else:
        print(f"  [FAIL] {error}")

    return resp


def send_chat_request(sock: socket.socket, question: str) -> dict | None:
    """Send ChatRequest, return ChatResponse."""
    print(f"\n{'='*60}")
    print(f"[2/2] Chat Request — \"{question}\"")

    msg = {
        "type": "ChatRequest",
        "request_id": str(uuid.uuid4()),
        "question": question,
    }

    print(f"  Sending...")
    t0 = time.time()
    sock.sendall(pack_message(msg))

    resp = recv_message(sock, timeout=60.0)
    elapsed = time.time() - t0
    print(f"  Response in {elapsed:.1f}s")

    if resp is None:
        print("  [FAIL] No response (timeout)")
        return None

    success = resp.get("success", False)
    answer = resp.get("answer", "")
    error = resp.get("error_message", "")

    if success:
        print(f"  [OK] Answer:\n{answer}")
    else:
        print(f"  [FAIL] {error}")

    return resp


def generate_test_tone(path: str, duration: float = 3.0,
                       rate: int = 16000, freq: float = 440.0) -> None:
    """Generate a simple sine-tone WAV file for testing."""
    import math

    n_samples = int(rate * duration)
    audio = []
    for i in range(n_samples):
        t = i / rate
        # 440Hz sine with fade-in/out
        envelope = min(1.0, i / 500, (n_samples - i) / 500)
        value = int(16000 * envelope * math.sin(2 * math.pi * freq * t))
        audio.append(value)

    raw = b""
    for v in audio:
        raw += struct.pack("<h", max(-32768, min(32767, v)))

    with wave.open(path, "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)  # 16-bit
        wf.setframerate(rate)
        wf.writeframes(raw)

    print(f"Generated test tone: {path} ({duration}s, {rate}Hz, mono 16-bit)")
    print("Note: this is a pure tone — iFlytek ASR will NOT recognize speech from it.")
    print("      Use a real speech recording for actual voice recognition testing.")


def main():
    parser = argparse.ArgumentParser(
        description="GEC6818 Voice Assistant — PC Test Client")
    parser.add_argument("--host", default="127.0.0.1", help="Server IP")
    parser.add_argument("--port", type=int, default=1234, help="Server port")
    parser.add_argument("--wav", help="Path to WAV file (16kHz/16bit/mono recommended)")
    parser.add_argument("--ask", help="Question to send after voice recognition")
    parser.add_argument("--gen-tone", metavar="PATH",
                        help="Generate a test-tone WAV file and exit")
    parser.add_argument("--text", help="Skip ASR, send this text directly to AI")
    args = parser.parse_args()

    # --gen-tone mode
    if args.gen_tone:
        generate_test_tone(args.gen_tone)
        return

    # Validate
    if not args.wav and not args.ask and not args.text:
        parser.error("Need --wav, --ask, or --text (or use --gen-tone)")

    # Connect
    print(f"Connecting to {args.host}:{args.port}...")
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    try:
        sock.connect((args.host, args.port))
    except ConnectionRefusedError:
        print(f"[FAIL] Connection refused — is the server running?")
        print(f"  Start it with: ./build/server/voice_server")
        return 1
    print(f"Connected.\n")

    try:
        # Voice recognition
        if args.wav:
            resp = send_voice_request(sock, args.wav)
            if resp and resp.get("success"):
                recognized = resp["recognized_text"]
                # If --ask not given, use recognized text as question
                if not args.ask and recognized:
                    print("\n  Using recognized text as AI question...")
                    args.ask = recognized

        # Direct text input (skip ASR)
        if args.text:
            args.ask = args.text

        # AI chat
        if args.ask:
            send_chat_request(sock, args.ask)

    except socket.timeout:
        print(f"\n[FAIL] Socket timeout")
        return 1
    except KeyboardInterrupt:
        print("\n\nInterrupted.")
    finally:
        sock.close()

    print(f"\n{'='*60}")
    print("Done.")


if __name__ == "__main__":
    sys.exit(main())
