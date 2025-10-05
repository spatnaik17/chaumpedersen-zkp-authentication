#!/bin/bash
# Run tests for Python ZKP Authentication System

echo "ZKP Authentication System - Running Tests"
echo "=========================================="
echo ""

# Check if pytest is installed
python3 -c "import pytest" 2>/dev/null
if [ $? -ne 0 ]; then
    echo "Installing test dependencies..."
    pip install pytest
    echo ""
fi

# Run tests
echo "Running tests..."
pytest tests/ -v

# Show summary
echo ""
if [ $? -eq 0 ]; then
    echo "✓ All tests passed!"
else
    echo "✗ Some tests failed"
    exit 1
fi
