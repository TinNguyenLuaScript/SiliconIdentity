# SiliconIdentity — Immutable Hardware Device Identifier Algorithm

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![Platform](https://img.shields.io/badge/Platform-Android%20%7C%20Linux%20%7C%20Windows-green.svg)](README.md)
[![Language](https://img.shields.io/badge/Language-C%2B%2B20%20%7C%20Java%2017-orange.svg)](README.md)
[![Zero-Dependency](https://img.shields.io/badge/Dependencies-Zero%20External-brightgreen.svg)](README.md)

**SiliconIdentity** is a high-reliability, zero-dependency hardware fingerprinting solution designed for **Android (Java / C++ NDK)** and **Linux** environments. It computes an immutable hardware identifier directly from low-level silicon and bootloader properties.

---

## 📑 Table of Contents

- [Key Features](#-key-features)
- [The 11 Immutable Hardware Properties](#-the-11-immutable-hardware-properties)
- [How the Algorithm Works](#-how-the-algorithm-works)
- [Repository Structure](#-repository-structure)
- [C++ Native Integration (Header-Only)](#-c-native-integration-header-only)
- [Java / Android SDK Integration](#-java--android-sdk-integration)
- [Build, Test & CLI Verification](#-build-test--cli-verification)
- [Test Vectors & Verification](#-test-vectors--verification)
- [License](#-license)

---

## 🌟 Key Features

* **1 Device = 1 Unique ID**: Generates a deterministic device fingerprint based on permanent silicon entropy.
* **Factory Reset Proof**: Survives complete factory resets, data wipes (`/data`), cache clearing, `ANDROID_ID` rotations, and carrier SIM card changes.
* **Zero External Dependencies**:
  * **C++**: Header-only library with a self-contained, standalone SHA-256 cryptographic engine. Does **not** require OpenSSL, BoringSSL, or Crypto++.
  * **Java**: Pure standard Java class with reflection. Zero third-party packages required.
* **100% Bit-Exact Cross-Platform Parity**: The C++ native engine and the Java runtime produce the exact same 16-hexadecimal and 64-hexadecimal keys on the same physical hardware.
* **Whitespace Normalization**: Automatically sanitizes and trims trailing spaces commonly injected into bootloader properties by MediaTek and Qualcomm vendor kernels.

---

## 🔬 The 11 Immutable Hardware Properties

SiliconIdentity extracts 11 non-volatile physical system properties initialized directly by the SoC bootloader and Linux kernel into `SystemProperties`:

| # | Property Key | Description | Immutability Level |
| :---: | :--- | :--- | :--- |
| **1** | `ro.boot.serialno` | Hardware serial number passed by bootloader command line | Fixed (Silicon/EEPROM) |
| **2** | `ro.serialno` | Unique SoC hardware serial identifier | Fixed (SoC Factory Fused) |
| **3** | `ro.product.board` | Mainboard hardware board name | Fixed (Motherboard Architecture) |
| **4** | `ro.board.platform` | Processor silicon platform (*e.g., mt6833, sm8450, exynos*) | Fixed (SoC Architecture) |
| **5** | `ro.boot.hardware` | Low-level SoC boot hardware identity | Fixed (SoC Platform) |
| **6** | `ro.hardware` | System hardware identifier | Fixed (Hardware Profile) |
| **7** | `ro.product.brand` | Device brand name from stock OEM vendor | Fixed (OEM Factory ROM) |
| **8** | `ro.product.manufacturer` | Original equipment manufacturer | Fixed (Hardware Manufacturer) |
| **9** | `ro.product.model` | Physical model number | Fixed (Device Model) |
| **10** | `ro.product.name` | Commercial product name | Fixed (Device Specification) |
| **11** | `ro.product.device` | Internal hardware board code name | Fixed (Device Platform) |

---

## ⚙️ How the Algorithm Works

```mermaid
flowchart LR
    A["11 System Properties
(Bootloader / SoC Kernel)"] --> B["Whitespace Trimming &
Sanitization"]
    B --> C["Entropy Accumulator
(key1:val1;key2:val2;...)"]
    C --> D["Pure SHA-256 Engine
(256-bit Digest)"]
    D --> E["16-Hex Key (64-bit)
8a98c9e54a7bcc1d"]
    D --> F["64-Hex Key (256-bit)
Full Cryptographic Hash"]
```

1. **Extraction & Sanitization**:
   Properties are extracted sequentially. Empty entries or properties returning `"unknown"` are filtered out. Each string is trimmed of leading/trailing whitespace.
2. **Entropy Accumulation**:
   Entries are accumulated into a formatted string:
   ```text
   ro.boot.serialno:VWMNGQVW9LTKE6Q4;ro.serialno:VWMNGQVW9LTKE6Q4;ro.product.board:k6833v1_64;...;
   ```
3. **Cryptographic Hashing**:
   The entropy string is processed by the SHA-256 algorithm.
4. **Key Output**:
   * **Compact 16-Hex Key**: First 8 bytes formatted as 16 lowercase hex characters (*e.g., `8a98c9e54a7bcc1d`*).
   * **Full 64-Hex Key**: Complete 32-byte (256-bit) digest formatted as 64 lowercase hex characters.

---

## 📁 Repository Structure

```text
D:/SiliconIdentity/
├── README.md                             # Comprehensive technical documentation (English)
├── LICENSE                               # MIT License
├── build.py                              # 1-Click build script & multi-target test runner
│
├── bin/                                  # Output directory for compiled binaries
│   ├── silicon_identity_arm64            # Standalone Android ARM64 CLI tool
│   └── test_silicon_identity.exe         # Host C++ test runner
│
├── cpp/                                  # C++ Native module
│   ├── include/
│   │   └── silicon_identity.hpp          # Header-only C++20/C++17 library (Zero-Dependency)
│   └── src/
│       └── main_cli.cpp                  # CLI inspector for Android shell / Linux
│
├── java/                                 # Java / Android SDK module
│   └── com/
│       └── silicon/
│           └── identity/
│               └── SiliconIdentity.java  # Standalone Java SDK class
│
└── tests/                                # Test suites
    └── test_silicon_identity.cpp         # NIST test vectors and entropy validation
```

---

## 💻 C++ Native Integration (Header-Only)

Simply copy [`cpp/include/silicon_identity.hpp`](file:///D:/SiliconIdentity/cpp/include/silicon_identity.hpp) into your project's include path.

### Example Usage:

```cpp
#include "silicon_identity.hpp"
#include <iostream>

int main() {
    // 1. Get the compact 16-character hexadecimal hardware key
    std::string compact_hardware_key = silicon::SiliconIdentity::get_unique_identifier_16_hex();
    std::cout << "Compact Device Key (16-Hex): " << compact_hardware_key << std::endl;

    // 2. Get the full 64-character (256-bit) SHA-256 key
    std::string full_hardware_key = silicon::SiliconIdentity::get_unique_identifier_full_sha256();
    std::cout << "Full Device Key (64-Hex):    " << full_hardware_key << std::endl;

    // 3. Inspect individual hardware property entries
    auto properties = silicon::SiliconIdentity::retrieve_raw_hardware_properties();
    for (const auto &entry : properties) {
        std::cout << entry.property_name << " = " << entry.property_value << std::endl;
    }

    return 0;
}
```

---

## 📱 Java / Android SDK Integration

Copy [`java/com/silicon/identity/SiliconIdentity.java`](file:///D:/SiliconIdentity/java/com/silicon/identity/SiliconIdentity.java) into your Android app package.

### Example Usage:

```java
package com.example.app;

import android.app.Activity;
import android.os.Bundle;
import android.util.Log;
import com.silicon.identity.SiliconIdentity;

public class MainActivity extends Activity {
    private static final String TAG = "AppIdentity";

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        // 1. Retrieve the compact 16-hex hardware key
        String deviceKey16 = SiliconIdentity.get_unique_identifier_16_hex(this);
        Log.i(TAG, "Compact Silicon Key: " + deviceKey16);

        // 2. Retrieve the full 64-hex 256-bit SHA key
        String fullShaKey = SiliconIdentity.get_unique_identifier_full_sha256(this);
        Log.i(TAG, "Full 256-bit Key:    " + fullShaKey);
    }
}
```

---

## 🚀 Build, Test & CLI Verification

The project includes an automated Python build runner (`build.py`):

```bash
python build.py
```

### Automated Steps:
1. **Host C++ Test Suite**: Compiles and runs `tests/test_silicon_identity.cpp` against NIST standard test vectors.
2. **Android ARM64 CLI Build**: Compiles `main_cli.cpp` using the Android NDK Clang++ toolchain with `-O3 -static-libstdc++ -s`.
3. **Live Device Verification**: If an Android device is connected via ADB, automatically pushes the binary to `/data/local/tmp/` and executes it, printing real-time hardware telemetry.

### Sample Live Device CLI Output:
```text
=========================================================================
  Silicon Identity - Immutable Hardware Identifier Inspector (ARM64/C++)
=========================================================================
[1] Physical Silicon Properties Retrieved (11 properties):
-------------------------------------------------------------------------
  * ro.boot.serialno           = VWMNGQVW9LTKE6Q4
  * ro.serialno                = VWMNGQVW9LTKE6Q4
  * ro.product.board           = k6833v1_64
  * ro.board.platform          = mt6833
  * ro.boot.hardware           = mt6833
  * ro.hardware                = mt6833
  * ro.product.brand           = OPPO
  * ro.product.manufacturer    = OPPO
  * ro.product.model           = CPH2339
  * ro.product.name            = CPH2339T2
  * ro.product.device          = OP52F3L1
-------------------------------------------------------------------------
[2] Accumulated Hardware Entropy String (290 chars):
  ro.boot.serialno:VWMNGQVW9LTKE6Q4;ro.serialno:VWMNGQVW9LTKE6Q4;ro.product.board:k6833v1_64;...
-------------------------------------------------------------------------
[3] Silicon Identity Hardware Keys:
  * Compact 16-Hex Key: 8a98c9e54a7bcc1d
  * Full 256-Bit SHA:   8a98c9e54a7bcc1dc8fb0451d8197a4dfb7201c73a13456d272ee9c1fa452e5e
=========================================================================
```

---

## 🧪 Test Vectors & Verification

The built-in test suite verifies compliance against official NIST FIPS 180-4 SHA-256 test vectors:

* **Vector 1**: `"abc"`
  * Expected: `ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad`
  * 16-Hex: `ba7816bf8f01cfea` $ightarrow$ **PASS**
* **Vector 2**: `""` (Empty String)
  * Expected: `e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855` $ightarrow$ **PASS**

---

## 📄 License

This project is licensed under the **MIT License**. See the [LICENSE](LICENSE) file for details.
