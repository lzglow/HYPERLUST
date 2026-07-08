#!/bin/bash

# Script to add Rubber Band library to Xcode project

PROJECT="/Users/laurenzarate/Desktop/HYPERLUST-Plugin/Builds/MacOSX/HYPERLUST.xcodeproj/project.pbxproj"

echo "Adding Rubber Band to Xcode project..."

# Backup original project file
cp "$PROJECT" "$PROJECT.backup3"

# Use Python for more reliable editing
python3 << 'EOF'
import re

project_file = "/Users/laurenzarate/Desktop/HYPERLUST-Plugin/Builds/MacOSX/HYPERLUST.xcodeproj/project.pbxproj"

with open(project_file, 'r') as f:
    content = f.read()

# Add header search paths to ALL occurrences
content = re.sub(
    r'(HEADER_SEARCH_PATHS = \(\n)',
    r'\1\t\t\t\t\t"/opt/homebrew/include",\n',
    content
)

# Add full path to static library instead of -lrubberband
content = re.sub(
    r'(OTHER_LDFLAGS = \(\n)',
    r'\1\t\t\t\t\t"/opt/homebrew/lib/librubberband.a",\n',
    content
)

# Also need to add dependencies for rubberband
content = re.sub(
    r'(OTHER_LDFLAGS = \(\n\t\t\t\t\t"/opt/homebrew/lib/librubberband\.a",\n)',
    r'\1\t\t\t\t\t"/opt/homebrew/lib/libsamplerate.a",\n\t\t\t\t\t"/opt/homebrew/lib/libsndfile.a",\n',
    content
)

with open(project_file, 'w') as f:
    f.write(content)

print("✓ Added Rubber Band library with full paths to all configurations")
EOF

echo ""
echo "✅ Rubber Band library configured!"
echo ""
echo "Next steps:"
echo "1. Close Xcode if it's open (Cmd+Q)"
echo "2. Reopen HYPERLUST.xcodeproj"
echo "3. Build (Cmd+B)"
echo ""
