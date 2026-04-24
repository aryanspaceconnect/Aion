#!/bin/bash
# scripts/start_sim_web.sh
# Starts the Simulated Web Server in the background

echo "Starting Simulated Web on http://localhost:8000..."

# Ensure python path is correct
export PYTHONPATH=$PYTHONPATH:.

# Check if uvicorn is installed
if ! command -v uvicorn &> /dev/null
then
    echo "uvicorn could not be found, installing..."
    pip install uvicorn fastapi
fi

# Run in background
nohup python3 sim/server.py > sim_web.log 2>&1 &
SIM_PID=$!

echo "Simulated Web started with PID $SIM_PID"
echo $SIM_PID > sim_web.pid
echo "Logs available in sim_web.log"

# Wait for it to boot
sleep 2
curl -I http://localhost:8000/
