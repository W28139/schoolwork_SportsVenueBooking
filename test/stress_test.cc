#include <iostream>
#include <vector>
#include <thread>
#include <chrono>
#include <atomic>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <nlohmann/json.hpp>

using namespace std;
using json = nlohmann::json;

atomic<int> success_count(0);
atomic<int> failure_count(0);
atomic<long long> total_latency(0); // 毫秒

void stress_worker(int requests_per_thread, string ip, int port) {
    for (int i = 0; i < requests_per_thread; ++i) {
        auto start = chrono::high_resolution_clock::now();
        
        int sock = socket(AF_INET, SOCK_STREAM, 0);
        sockaddr_in serv_addr;
        serv_addr.sin_family = AF_INET;
        serv_addr.sin_port = htons(port);
        inet_pton(AF_INET, ip.c_str(), &serv_addr.sin_addr);

        if (connect(sock, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) >= 0) {
            // 发送查询请求
            json j;
            j["msgid"] = 5; // QUERY_VENUE_MSG
            j["date"] = "2023-11-11";
            string s = j.dump();
            
            send(sock, s.c_str(), s.length(), 0);

            char buffer[4096] = {0};
            if (recv(sock, buffer, sizeof(buffer), 0) > 0) {
                success_count++;
            } else {
                failure_count++;
            }
        } else {
            failure_count++;
        }
        close(sock);

        auto end = chrono::high_resolution_clock::now();
        total_latency += chrono::duration_cast<chrono::milliseconds>(end - start).count();
    }
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        cout << "Usage: ./stress_test [threads] [requests_per_thread]" << endl;
        return -1;
    }

    int thread_num = atoi(argv[1]);
    int req_per_thread = atoi(argv[2]);

    cout << "Starting stress test with " << thread_num << " threads..." << endl;
    auto start_time = chrono::high_resolution_clock::now();

    vector<thread> threads;
    for (int i = 0; i < thread_num; ++i) {
        threads.emplace_back(stress_worker, req_per_thread, "127.0.0.1", 8888);
    }

    for (auto& t : threads) t.join();

    auto end_time = chrono::high_resolution_clock::now();
    chrono::duration<double> diff = end_time - start_time;

    cout << "----------------Result----------------" << endl;
    cout << "Total Requests: " << thread_num * req_per_thread << endl;
    cout << "Success: " << success_count << endl;
    cout << "Failure: " << failure_count << endl;
    cout << "Total Time: " << diff.count() << " s" << endl;
    cout << "QPS: " << (success_count / diff.count()) << " req/s" << endl;
    cout << "Avg Latency: " << (total_latency / (double)success_count) << " ms" << endl;

    return 0;
}