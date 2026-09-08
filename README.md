# Digital Evidence Tracker

A Windows desktop application for recording, managing, and verifying digital evidence files.

The application allows users to register digital evidence along with important metadata such as the evidence ID, file name, file path, investigator, case ID, and status. It also calculates and stores a **SHA-256 hash** of each evidence file to help verify its integrity.

## Features

* Add and track digital evidence records
* Browse and select evidence files
* Automatically retrieve file names from selected paths
* Store evidence metadata, including:

  * Evidence ID
  * File name
  * File path
  * File size
  * Investigator
  * Case ID
  * Evidence status
* Generate a **SHA-256 hash** for each evidence file
* Verify evidence integrity by comparing file hashes
* Display stored evidence records in a ListView
* Refresh and review tracked evidence records
* Store evidence records locally in a binary data file

## How It Works

When a user adds a piece of digital evidence:

1. The user selects a file using the Browse option.
2. The application records the evidence metadata.
3. The application calculates the file size.
4. A SHA-256 hash is generated for the selected file.
5. The evidence record and its hash are stored in `evidence.dat`.

When evidence is verified, the application recalculates the SHA-256 hash of the selected file and compares it with the stored hash.

If both hashes match, the file has not changed since it was recorded.

```text
Digital Evidence File
        ↓
Metadata Collection
        ↓
SHA-256 Hash Generation
        ↓
Store Record in evidence.dat
        ↓
Later Verification
        ↓
Recalculate SHA-256 Hash
        ↓
Compare Hashes
        ↓
Integrity Result
```

## Tech Stack

* **Language:** C
* **Platform:** Windows
* **GUI Framework:** Win32 API
* **Cryptography:** Windows BCrypt API
* **Data Storage:** Binary file storage
* **UI Components:** Windows Common Controls and ListView

## Project Structure

```text
digital-evidence-tracker/
│
├── .vscode/              # VS Code configuration
├── evidence.dat          # Local binary evidence database
├── ui.c                  # Main application source code
├── ui.rc                 # Windows resource file
├── ui.manifest           # Application manifest
├── ui.res                # Compiled resources
└── ui.exe                # Compiled application executable
```

## Core Functionality

### Evidence Management

The application stores each evidence record using an `Evidence` structure containing:

* Evidence ID
* File name
* File path
* File size
* Investigator
* Case ID
* Status
* SHA-256 hash

### SHA-256 Hashing

The application uses the **Windows BCrypt API** to generate a SHA-256 hash for each evidence file.

The hash acts as a digital fingerprint of the file.

If the file is modified, its SHA-256 hash will change. This allows the application to detect whether the evidence file has been altered.

### Evidence Verification

The verification process:

1. Reads the stored evidence record.
2. Locates the associated file.
3. Calculates a new SHA-256 hash.
4. Compares the newly generated hash with the stored hash.
5. Displays whether the evidence integrity has been maintained.

## Building the Project

This project is designed for Windows.

You will need:

* A Windows machine
* A C compiler compatible with the Windows API, such as MinGW/GCC or Microsoft Visual C++
* Windows SDK libraries

The project uses the following Windows libraries:

```text
windows.h
commctrl.h
commdlg.h
bcrypt.h
```

### Example Compilation Using MinGW

```bash
gcc ui.c -o ui.exe -lcomctl32 -lcomdlg32 -lbcrypt
```

> The exact compilation command may vary depending on your compiler and development environment.

## Usage

1. Run the application.
2. Enter an Evidence ID.
3. Click **Browse** and select the evidence file.
4. Enter the investigator, case ID, and evidence status.
5. Click **Add Evidence**.
6. The application calculates the file size and SHA-256 hash before storing the record.
7. Use **Refresh List** to view stored evidence.
8. Select an evidence record and use **Verify Evidence** to check the integrity of the associated file.

## Data Storage

Evidence records are stored locally in:

```text
evidence.dat
```

The file uses binary storage to save the evidence records.

## Future Improvements

* Search and filter evidence records
* Edit and delete evidence entries
* Use a database instead of a binary file
* Export evidence reports
* Add user authentication
* Improve evidence-chain tracking
* Add timestamps for evidence registration and verification
* Support additional cryptographic hashing algorithms
* Improve error logging and audit trails

## Learning Outcomes

This project explores:

* C programming
* Win32 desktop application development
* File handling
* Binary file storage
* Data structures
* Windows API programming
* SHA-256 hashing
* Digital evidence integrity verification

## Author

**Prerna Patro**

GitHub: https://github.com/prernapatro
