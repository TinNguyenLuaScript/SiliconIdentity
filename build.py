#!/usr/bin/env python3
"""
SiliconIdentity - Automated Build & Test Runner
Supports Windows, Linux, and macOS.
"""

import os
import sys
import glob
import shutil
import subprocess

REPO_DIR = os.path.dirname(os.path.abspath(__file__))
BIN_DIR = os.path.join(REPO_DIR, "bin")
CPP_INCLUDE_DIR = os.path.join(REPO_DIR, "cpp", "include")
CPP_SRC_DIR = os.path.join(REPO_DIR, "cpp", "src")
TESTS_DIR = os.path.join(REPO_DIR, "tests")

def log_section(title: str):
    print("=" * 75)
    print(f"  {title}")
    print("=" * 75)

def run_checked(command, cwd=REPO_DIR):
    print(f"[*] Running: {' '.join(command)}")
    result = subprocess.run(command, cwd=cwd)
    if result.returncode != 0:
        print(f"[ERROR] Command failed with exit code {result.returncode}")
        sys.exit(result.returncode)

def find_host_compiler():
    """Finds clang++ or g++ on the host machine."""
    for compiler in ["clang++", "g++"]:
        found = shutil.which(compiler)
        if found:
            return found
    return None

def find_ndk_arm64_clang():
    """Auto-detects Android NDK aarch64 Clang++ compiler."""
    ndk_candidates = []
    
    # 1. Environment variables
    for env_var in ["ANDROID_NDK_HOME", "ANDROID_NDK_ROOT", "NDK_HOME"]:
        path = os.environ.get(env_var)
        if path and os.path.isdir(path):
            ndk_candidates.append(path)
            
    # 2. Check Android SDK directory
    sdk_root = os.environ.get("ANDROID_HOME") or os.environ.get("ANDROID_SDK_ROOT")
    if sdk_root and os.path.isdir(os.path.join(sdk_root, "ndk")):
        ndk_dirs = glob.glob(os.path.join(sdk_root, "ndk", "*"))
        ndk_dirs.sort(reverse=True)
        ndk_candidates.extend(ndk_dirs)
        
    # 3. Known standard installation paths
    default_paths = [
        r"D:\Android\Sdk\ndk",
        r"C:\Android\Sdk\ndk",
        os.path.expanduser("~/Android/Sdk/ndk"),
        os.path.expanduser("~/Library/Android/sdk/ndk"),
    ]
    for dp in default_paths:
        if os.path.isdir(dp):
            subdirs = glob.glob(os.path.join(dp, "*"))
            subdirs.sort(reverse=True)
            ndk_candidates.extend(subdirs)

    # Search for aarch64-linux-android*-clang++ in candidates
    for ndk_dir in ndk_candidates:
        toolchain_llvm = os.path.join(ndk_dir, "toolchains", "llvm", "prebuilt")
        if not os.path.isdir(toolchain_llvm):
            continue
        for host_prebuilt in os.listdir(toolchain_llvm):
            bin_dir = os.path.join(toolchain_llvm, host_prebuilt, "bin")
            if os.path.isdir(bin_dir):
                # Search for android29+ aarch64 clang++
                pattern = os.path.join(bin_dir, "aarch64-linux-android*clang++*")
                matches = glob.glob(pattern)
                if matches:
                    matches.sort(reverse=True)
                    return matches[0]
                    
    return None

def main():
    os.makedirs(BIN_DIR, exist_ok=True)

    # -------------------------------------------------------------------------
    # 1. Compile & Run Host C++ Unit Tests
    # -------------------------------------------------------------------------
    log_section("[1/3] Building & Running Host C++ Unit Tests")
    host_compiler = find_host_compiler()
    if not host_compiler:
        print("[WARNING] Neither clang++ nor g++ was found in PATH. Skipping host unit test build.")
    else:
        exe_ext = ".exe" if sys.platform == "win32" else ""
        host_test_exe = os.path.join(BIN_DIR, f"test_silicon_identity{exe_ext}")
        run_checked([
            host_compiler,
            "-std=c++20",
            "-O2",
            f"-I{CPP_INCLUDE_DIR}",
            os.path.join(TESTS_DIR, "test_silicon_identity.cpp"),
            "-o", host_test_exe
        ])
        print("[*] Executing unit test suite...")
        run_checked([host_test_exe])

    # -------------------------------------------------------------------------
    # 2. Compile ARM64 Android Standalone CLI
    # -------------------------------------------------------------------------
    log_section("[2/3] Building Android ARM64 Standalone Binary")
    ndk_clang = find_ndk_arm64_clang()
    arm64_cli_bin = os.path.join(BIN_DIR, "silicon_identity_arm64")
    if ndk_clang:
        print(f"[*] Using Android NDK Clang: {ndk_clang}")
        run_checked([
            ndk_clang,
            "-std=c++20",
            "-O3",
            "-static-libstdc++",
            "-fuse-ld=lld",
            "-s",
            f"-I{CPP_INCLUDE_DIR}",
            os.path.join(CPP_SRC_DIR, "main_cli.cpp"),
            "-o", arm64_cli_bin
        ])
        print(f"[SUCCESS] Generated ARM64 CLI: {arm64_cli_bin} ({os.path.getsize(arm64_cli_bin)} bytes)")
    else:
        print("[WARNING] Android NDK toolchain not found. Skipping ARM64 standalone build.")

    # -------------------------------------------------------------------------
    # 3. Test on Connected Android Device (if any)
    # -------------------------------------------------------------------------
    log_section("[3/3] Device ADB Execution Verification")
    adb_cmd = shutil.which("adb")
    if adb_cmd:
        adb_devices_result = subprocess.run([adb_cmd, "devices"], capture_output=True, text=True)
        device_lines = [l for l in adb_devices_result.stdout.strip().split("\n")[1:] if "\tdevice" in l]
        if device_lines and os.path.exists(arm64_cli_bin):
            target_device = device_lines[0].split("\t")[0]
            print(f"[*] Target connected device: {target_device}")
            remote_path = "/data/local/tmp/silicon_identity_arm64"
            run_checked([adb_cmd, "-s", target_device, "push", arm64_cli_bin, remote_path])
            run_checked([adb_cmd, "-s", target_device, "shell", "chmod", "755", remote_path])
            print(f"[*] Running CLI on device {target_device}:\n")
            subprocess.run([adb_cmd, "-s", target_device, "shell", remote_path])
        else:
            print("[!] No active ADB device found or ARM64 binary missing. Skipped live device test.")
    else:
        print("[!] ADB not found in PATH. Skipped live device test.")

    print("\n" + "=" * 75)
    print("  [SUCCESS] All SiliconIdentity tasks completed successfully!")
    print("=" * 75)

if __name__ == "__main__":
    main()
