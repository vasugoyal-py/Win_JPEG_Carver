# Custom JPEG Carver

A hybrid command-line and GUI data recovery tool written entirely in C. It performs raw file carving to recover deleted JPEG images from unmounted disks, memory cards, or raw disk images (`.vhd`, `.img`, `.raw`).

The entire carving engine—including signature scanning, buffering, and file state tracking—is implemented from scratch in native C, with no external forensic libraries or dependencies.

---

# How It Works

Rather than parsing a file system (FAT32, NTFS, etc.) to locate deleted file entries, this tool treats the storage medium as a raw, contiguous stream of bytes and bypasses the file system entirely.

The recovery process works as follows:

1. The disk image is read sector-by-sector in fixed **512-byte chunks**, matching the physical sector size used by most storage devices.
2. Each sector is checked for the standard JPEG **Start of Image (SOI)** signature:

   ```
   FF D8 FF Ex
   ```

   where the final byte can be any value in the **E0–EF** range (covering JFIF and EXIF variants).

3. When a JPEG signature is detected:
   - Any currently open output file is closed.
   - A new JPEG file is created.
   - The detected sector becomes the beginning of the recovered image.

4. Every subsequent sector is written directly into the current output file until:
   - another JPEG signature is encountered (starting a new image), or
   - the end of the input disk image is reached.

Only one output file is ever open at a time, keeping the carving process simple and memory-efficient.

---

# Memory & Safety

## Constant Memory Usage

The program never loads the entire disk image into memory.

Instead, it keeps only a **single 512-byte buffer** in RAM while processing the disk sequentially. Memory usage therefore remains constant regardless of the size of the input image.

This approach has been tested on disk images hundreds of megabytes in size and scales identically to multi-terabyte drives.

---

## 50 MB Maximum File Size

Blind file carving has no knowledge of a file's true ending because it ignores the file system.

Without a safeguard, the final recovered JPEG would continue absorbing every remaining byte on the disk—including unallocated space, unrelated file types, and padding—until the end of the image. A legitimate 10 MB photograph could therefore become hundreds of megabytes in size.

To prevent this, recovered files are limited to **50 MB**.

This threshold is comfortably larger than virtually all real-world JPEG photographs while preventing runaway file growth.

---

## Native Windows File & Folder Pickers

When executed **without command-line arguments**, the program automatically opens native Windows Explorer dialogs using the Win32 API:

- **GetOpenFileName()** — Select the input disk image.
- **SHBrowseForFolder()** — Select the output directory.

This allows the program to be used without manually typing file paths.

---

# Compilation (Windows)

The GUI fallback uses the Win32 API (`windows.h`, `commdlg.h`, `shlobj.h`) and therefore must be compiled on Windows using **MinGW-w64 GCC** (such as MSYS2's UCRT64 or MinGW64 environment).

## Standard Build

```bash
gcc recover.c -o recover.exe -lcomdlg32 -lole32 -lshell32
```

## Static Build (Recommended)

Produces a single portable executable with no MinGW runtime DLL dependencies.

```bash
gcc recover.c -o recover.exe -static -static-libgcc -lcomdlg32 -lole32 -lshell32
```

### Build Flags

| Flag | Purpose |
|------|---------|
| `-lcomdlg32` | Common dialog library used for the Open File dialog |
| `-lole32` | COM and Shell memory management required by the folder picker |
| `-lshell32` | Shell API used for the Browse For Folder dialog |
| `-static -static-libgcc` | Statically links the C runtime and GCC support libraries into the executable |

---

# Usage

## Command-Line Mode

```bash
recover.exe INPUT_FILE OUTPUT_DIRECTORY
```

## GUI Mode

Launches native Windows file and folder picker dialogs.

```bash
recover.exe
```

---

# Limitations

- **JPEG only.** Detects only the standard JFIF/EXIF JPEG Start-of-Image signature.
- **No end-of-file detection.** Recovery ends only when another JPEG signature is encountered or the 50 MB size cap is reached. The JPEG End-of-Image marker (`FF D9`) is intentionally ignored because it may legitimately appear inside embedded thumbnails and metadata.
- **Fragmented files are not reassembled.** Only the contiguous portion of a fragmented JPEG can be recovered correctly.
- **Signature-based recovery only.** The tool does not parse FAT32, NTFS, exFAT, or any other file system metadata.

---

# Features

- Raw sector-by-sector JPEG carving
- Reads storage in 512-byte hardware sectors
- Constant memory usage (single 512-byte buffer)
- Recover from `.vhd`, `.img`, `.raw`, and other raw disk images
- Native Windows file and folder picker dialogs
- Command-line and GUI operation
- Written entirely in ISO C
- No external forensic libraries
- Static build option for a portable executable
```
