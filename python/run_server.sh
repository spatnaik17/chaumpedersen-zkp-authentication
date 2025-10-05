#!/bin/bash
# Quick start script for Python ZKP Authentication Server

echo "ZKP Authentication Server - Python Implementation"
echo "=================================================="
echo ""

# Check if dependencies are installed
python3 -c "import flask" 2>/dev/null
if [ $? -ne 0 ]; then
    echo "Installing dependencies..."
    pip install -r requirements.txt
    echo ""
fi

# Start the server
cd server
echo "Starting server on port 8080..."
echo "Press Ctrl+C to stop"
echo ""
python3 main.py "$@"
