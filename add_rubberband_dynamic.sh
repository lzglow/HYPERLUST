#!/bin/bash
cd /Users/laurenzarate/Desktop/HYPERLUST-Plugin/Builds/MacOSX

# Backup
cp HYPERLUST.xcodeproj/project.pbxproj HYPERLUST.xcodeproj/project.pbxproj.backup_dynamic

# Use Python to add dynamic libraries
python3 << 'PYTHON_EOF'
import re

with open('HYPERLUST.xcodeproj/project.pbxproj', 'r') as f:
    content = f.read()

# Add library search path
content = re.sub(
    r'(HEADER_SEARCH_PATHS = \(\s*"[^"]*opt/homebrew/include[^"]*",?\s*\);)',
    r'\1\n\t\t\t\tLIBRARY_SEARCH_PATHS = (\n\t\t\t\t\t"/opt/homebrew/lib",\n\t\t\t\t);',
    content,
    flags=re.MULTILINE
)

# Add linker flags with dynamic libraries
content = re.sub(
    r'(OTHER_LDFLAGS = \([^)]*\);)',
    lambda m: m.group(0)[:-2] + '\n\t\t\t\t\t"-lrubberband",\n\t\t\t\t\t"-lsamplerate",\n\t\t\t\t);',
    content
)

with open('HYPERLUST.xcodeproj/project.pbxproj', 'w') as f:
    f.write(content)

print("✓ Added Rubber Band dynamic libraries")
PYTHON_EOF

echo "Done! Library search paths and dynamic linker flags added."
