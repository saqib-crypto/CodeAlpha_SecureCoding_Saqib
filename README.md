# CodeAlpha Secure Coding Review

## Project
**Supermarket Billing System (C++)**

This repository contains an updated version of a C++ console-based supermarket billing system reviewed as part of the CodeAlpha Cybersecurity Internship.

## Main security improvements
- Removed the hardcoded administrator password from the source code. The program reads the configured password from the `SUPERMARKET_ADMIN_PASSWORD` environment variable.
- Added a limit of three incorrect administrator login attempts for the current program session.
- Improved product-file loading checks and validation; malformed records are reported and skipped.
- Improved product-file saving by writing to a temporary file and using a backup during replacement.
- Added additional numeric and billing-total validation and checks around sales/invoice file writes.

## Build
Requires a C++17 compiler such as g++.

```bash
g++ -std=c++17 -Wall -Wextra main.cpp -o supermarket
```

## Run (PowerShell)
Set the environment variable in the same terminal session before running:

```powershell
$env:SUPERMARKET_ADMIN_PASSWORD="ChooseYourOwnPassword"
.\supermarket.exe
```

Do not commit real passwords or credentials to GitHub.

## Testing and limitations
- The updated source was compiled successfully with g++ using C++17 and warning flags in a separate build environment.
- On the developer's Windows laptop, Windows Application Control blocked execution of the generated executable. Runtime behavior therefore could not be fully verified on that machine.
- The inventory update and sales/invoice writes are not a fully atomic transaction. If a later sales or invoice write fails after inventory is saved, records may become inconsistent.
- The environment-variable password and in-session attempt limit are basic project-level improvements, not production-grade authentication. A production system should use a dedicated authentication design and a password-hashing algorithm such as Argon2id, bcrypt, scrypt, or PBKDF2.

## Files
- `main.cpp` — reviewed and updated C++ source code.
- `Secure_Coding_Review_Report.pdf` — summary of findings, changes, testing and limitations.

