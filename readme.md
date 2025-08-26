
```warp-runnable-command
xhost +
```

### User running the complete application pipeline in local mode
```warp-runnable-command
docker run --gpus all \
    -v $(pwd):/app \
    -v /tmp/.X11-unix:/tmp/.X11-unix \
    -e DISPLAY=$DISPLAY \
    -e XAUTHORITY=$XAUTHORITY \
    --privileged \
    --rm \
    -it edu/xr-app \
    bash -c "cd /app/xr-service-architecture && ./scripts/run_local_app.sh 172.17.0.3 5000 172.17.0.2 5001 30 1920 1080"
```

### User running the pipeline application in remote mode
```warp-runnable-command
docker run \
    -v $(pwd):/app \
    -v /tmp/.X11-unix:/tmp/.X11-unix \
    -e DISPLAY=$DISPLAY \
    --rm \
    -it edu/xr-app \
    bash -c "cd /app/xr-service-architecture && ./scripts/run_app_remote.sh 172.17.0.3 5000 172.17.0.2 5001 30 1920 1080"
```

### Start Server  
```warp-runnable-command
docker run --gpus all \
    -v $(pwd):/app \
    --rm \
    -it edu/xr-app \
    bash -c "cd /app/xr-service-architecture && \scripts/run_app_server.sh 172.17.0.2 5001"
```
