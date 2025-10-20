import requests
import time
import argparse
import numpy as np
from concurrent.futures import ThreadPoolExecutor, as_completed
from prometheus_client import start_http_server, Summary, Counter

# --- Prometheus Metrics Definition ---
# A Summary to track request latency distribution (quantiles)
REQUEST_LATENCY = Summary('http_request_latency_seconds', 'HTTP Request Latency')
# A Counter to track the total number of requests by status (success/fail)
REQUESTS_TOTAL = Counter('http_requests_total', 'Total HTTP Requests', ['status'])

def make_request(url):
    """
    Makes a single HTTP GET request and measures its latency.
    Returns a tuple of (status, latency).
    'status' is 'success' or 'fail'.
    'latency' is the response time in seconds.
    """
    start_time = time.time()
    try:
        # Using a timeout to prevent the script from hanging indefinitely
        response = requests.get(url, timeout=5)
        latency = time.time() - start_time
        if response.status_code == 200:
            REQUESTS_TOTAL.labels('success').inc()
            REQUEST_LATENCY.observe(latency)
            return 'success', latency
        else:
            REQUESTS_TOTAL.labels('fail').inc()
            return 'fail', latency
    except requests.exceptions.RequestException as e:
        latency = time.time() - start_time
        print(f"Request failed: {e}")
        REQUESTS_TOTAL.labels('fail').inc()
        return 'fail', latency

def run_load_test(url, total_requests, concurrency):
    """
    Runs the load test with the specified number of requests and concurrency level.
    """
    print(f"--- Starting Load Test ---")
    print(f"URL: {url}")
    print(f"Total Requests: {total_requests}")
    print(f"Concurrency Level: {concurrency}")
    print("--------------------------\n")

    latencies = []
    success_count = 0
    fail_count = 0

    start_time = time.time()

    with ThreadPoolExecutor(max_workers=concurrency) as executor:
        # Submit all requests to the thread pool
        future_to_url = {executor.submit(make_request, url): i for i in range(total_requests)}

        for i, future in enumerate(as_completed(future_to_url)):
            try:
                status, latency = future.result()
                if status == 'success':
                    success_count += 1
                    latencies.append(latency)
                else:
                    fail_count += 1
            except Exception as exc:
                print(f'Request generated an exception: {exc}')
                fail_count += 1
            
            # Print progress
            progress = (i + 1) / total_requests * 100
            print(f"Progress: {i + 1}/{total_requests} ({progress:.2f}%)", end='\r')

    total_time = time.time() - start_time
    print("\n\n--- Load Test Finished ---")
    print_summary(total_time, total_requests, success_count, fail_count, latencies)


def print_summary(total_time, total_requests, success_count, fail_count, latencies):
    """
    Calculates and prints the performance summary.
    """
    print("\n--- Performance Summary ---")
    
    # Throughput
    if total_time > 0:
        rps = total_requests / total_time
        print(f"Throughput: {rps:.2f} requests/sec")
    else:
        print("Throughput: N/A (duration was zero)")

    print(f"Total Time:   {total_time:.2f} seconds")
    print(f"Total Requests: {total_requests}")
    print(f"Successful:   {success_count}")
    print(f"Failed:       {fail_count}")

    if latencies:
        # Latency Metrics
        avg_latency = np.mean(latencies) * 1000
        min_latency = np.min(latencies) * 1000
        max_latency = np.max(latencies) * 1000
        p95_latency = np.percentile(latencies, 95) * 1000
        
        print("\n--- Latency (ms) ---")
        print(f"Average: {avg_latency:.2f} ms")
        print(f"Min:     {min_latency:.2f} ms")
        print(f"Max:     {max_latency:.2f} ms")
        print(f"P95:     {p95_latency:.2f} ms")
    else:
        print("\nNo successful requests to calculate latency.")

    print("---------------------------\n")


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description="HTTP Load Testing Tool")
    parser.add_argument("--url", type=str, required=True, help="The URL to test.")
    parser.add_argument("--requests", "-r", type=int, default=1000, help="Total number of requests to send.")
    parser.add_argument("--concurrency", "-c", type=int, default=50, help="Number of concurrent users.")
    args = parser.parse_args()

    # Start the Prometheus metrics server on port 8000
    start_http_server(8000)
    print("Prometheus metrics server started on http://localhost:8000")

    run_load_test(args.url, args.requests, args.concurrency)
