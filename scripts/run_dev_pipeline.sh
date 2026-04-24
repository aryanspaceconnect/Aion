#!/bin/bash
# scripts/run_dev_pipeline.sh

# 1. Start Sim Web
./scripts/start_sim_web.sh

# Wait for boot
sleep 2

# 2. Run Python Pipeline
echo "Running AION Dev Pipeline..."
python3 src/main.py --config configs/profiles/dev.yaml

# 3. Kill Sim Web
if [ -f sim_web.pid ]; then
    kill $(cat sim_web.pid)
    rm sim_web.pid
fi

# 4. Check results
if [ -f acceptance_report/latest_run.json ]; then
    echo "Pipeline Success! Metrics generated."
    cat acceptance_report/latest_run.json
else
    echo "Pipeline Failed!"
    exit 1
fi
