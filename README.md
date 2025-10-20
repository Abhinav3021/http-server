High-Performance HTTP Server & Load Testing Framework

This project provides the foundational components for a high-performance C++ HTTP server and a Python-based load testing and monitoring framework, mirroring the architecture of production-grade web services.

Project Components

1. C++ HTTP Server (http_server/)

A simple, multi-threaded HTTP/1.1 server built in C++. It's designed for high concurrency using a thread pool architecture.

Features:

Multi-threaded: Uses a fixed-size thread pool to handle multiple client connections concurrently.

Socket-based: Built on low-level POSIX sockets for maximum control and performance.

HTTP/1.1 Compliant: Handles basic GET requests and serves a static response.

Extensible: The request handling logic is separated, making it easy to add more complex routing and functionality.

2. Python Load Tester (load_tester/)

A powerful, automated load testing suite to benchmark the HTTP server's performance.

Features:

High Concurrency: Uses a thread pool to simulate thousands of concurrent users.

Performance Metrics: Calculates and displays key metrics:

Total Requests & Failures

Throughput (Requests/Second)

Average, Min, Max, and P95 Latency

Prometheus Integration: Exposes metrics on a separate port (:8000) for real-time monitoring.

How to Run the Project

Prerequisites

For C++ Server: A C++ compiler (g++), make, and pthreads.

For Python Load Tester: Python 3.x and pip.

For Monitoring (Optional): Docker, Prometheus, and Grafana.

Step 1: Compile and Run the C++ HTTP Server

First, navigate to the server directory, compile the code using the Makefile, and run the executable.

# Go to the server directory
cd http_server

# Compile the C++ code
make

# Run the server (it will listen on port 8080)
./http_server


The server will print a message indicating it's listening on port 8080.

Step 2: Set Up and Run the Python Load Tester

In a new terminal, navigate to the load tester directory, install the required Python packages, and run the script.

# Go to the load tester directory
cd load_tester

# Install Python dependencies
pip install requests numpy prometheus-client

# Run the load test against the server
# Adjust --requests and --concurrency as needed
python load_tester.py --url http://localhost:8080 --requests 10000 --concurrency 100


The script will run the load test and print a summary of the performance metrics. It will also start a server on http://localhost:8000 to expose live metrics for Prometheus.

Step 3: (Optional) Monitoring with Prometheus & Grafana

You can monitor the load test in real-time using Prometheus to scrape the metrics and Grafana to visualize them.

1. Prometheus Configuration

Create a file named prometheus.yml with the following content:

global:
  scrape_interval: 5s

scrape_configs:
  - job_name: 'load_tester'
    static_configs:
      - targets: ['host.docker.internal:8000'] # Use this if Prometheus is in Docker on Mac/Windows
      # - targets: ['localhost:8000'] # Use this if Prometheus is running on the host


2. Run Prometheus and Grafana

The easiest way is to use Docker.

# Run Prometheus with the custom config file
docker run -d --name prometheus -p 9090:9090 \
    -v $(pwd)/prometheus.yml:/etc/prometheus/prometheus.yml \
    prom/prometheus

# Run Grafana
docker run -d --name grafana -p 3000:3000 grafana/grafana


3. Configure Grafana

Open your browser and go to http://localhost:3000 (admin/admin).

Add Data Source:

Go to Configuration > Data Sources > Add data source.

Select "Prometheus".

Set the URL to http://host.docker.internal:9090 (or http://localhost:9090).

Click "Save & Test".

Create a Dashboard:

Go to Dashboards > New > New Dashboard > Add visualization.

Select the Prometheus data source.

Use PromQL queries to build panels. Examples:

Throughput (RPS): rate(http_requests_total[1m])

P95 Latency: http_request_latency_seconds{quantile="0.95"}

Error Rate: rate(http_requests_total{status="fail"}[1m]) / rate(http_requests_total[1m])

This setup provides a complete, end-to-end environment for developing, testing, and monitoring a high-performance web service.