#!/bin/bash
# waits until the practice run ends
cd $(dirname $0); while kill -0 $(cat practice.pid) 2>/dev/null; do sleep 15; done; cat run-practice.txt | cut -c1-200
