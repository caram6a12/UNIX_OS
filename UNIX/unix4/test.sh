#!/bin/bash
for i in $(seq 1 9); do
    curl -s "localhost:8080/?n=1000000"
done
sleep 8
docker compose logs worker | grep done
