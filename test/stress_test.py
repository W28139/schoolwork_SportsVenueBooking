import asyncio
import json
import time
import random
import statistics
from datetime import datetime, timedelta

# --- 配置区 ---
SERVER_IP = '127.0.0.1'  # 替换为你的云服务器 IP
SERVER_PORT = 8888        # 替换为你的服务器端口
CONCURRENT_USERS = 100    # 并发连接数
TOTAL_REQUESTS = 1000     # 总请求数
TEST_DATE = (datetime.now() + timedelta(days=1)).strftime("%Y-%m-%d")

# 消息类型定义 (对应 Common.h)
LOGIN_MSG = 1
REG_MSG = 3
QUERY_VENUE_MSG = 5
BOOK_VENUE_MSG = 7

class StressTester:
    def __init__(self):
        self.latencies = []
        self.success_count = 0
        self.fail_count = 0

    async def send_request(self, msg_dict):
        """发送 JSON 请求并等待响应"""
        start_time = time.time()
        try:
            reader, writer = await asyncio.open_connection(SERVER_IP, SERVER_PORT)
            
            # 序列化 JSON 并发送
            payload = json.dumps(msg_dict).encode('utf-8')
            writer.write(payload)
            await writer.drain()

            # 读取响应
            data = await reader.read(4096)
            latency = (time.time() - start_time) * 1000 # 毫秒
            
            if data:
                resp = json.loads(data.decode('utf-8'))
                if resp.get("errno") == 0 or "venue" in resp:
                    self.success_count += 1
                else:
                    self.fail_count += 1
                self.latencies.append(latency)
            
            writer.close()
            await writer.wait_closed()
        except Exception as e:
            self.fail_count += 1
            # print(f"Error: {e}")

    async def test_mysql_load(self):
        """测试 注册+登录 (MySQL 密集型)"""
        print(f"\n[测试] 正在进行 MySQL 密集型压测 (注册 & 登录)...")
        tasks = []
        for i in range(TOTAL_REQUESTS):
            uid = random.randint(100000, 999999)
            # 模拟注册
            reg_msg = {
                "msgid": REG_MSG,
                "name": f"user_{uid}_{i}",
                "password": "password123"
            }
            tasks.append(self.send_request(reg_msg))
        await asyncio.gather(*tasks)

    async def test_redis_load(self):
        """测试 场地查询 (Redis 缓存密集型)"""
        print(f"\n[测试] 正在进行 Redis 缓存查询压测...")
        self.reset_stats()
        query_msg = {
            "msgid": QUERY_VENUE_MSG,
            "date": TEST_DATE
        }
        tasks = [self.send_request(query_msg) for _ in range(TOTAL_REQUESTS)]
        await asyncio.gather(*tasks)

    async def test_high_concurrency_booking(self):
        """测试 抢夺同一场地 (分布式锁/一致性)"""
        print(f"\n[测试] 正在模拟高并发抢单 (分布式锁机制)...")
        self.reset_stats()
        # 假设场地 ID 为 1，时段为 3
        book_msg = {
            "msgid": BOOK_VENUE_MSG,
            "user_id": random.randint(1, 100),
            "venue_id": 1,
            "date": TEST_DATE,
            "time_slot": 3
        }
        # 模拟 100 个人同时抢这一个坑位
        tasks = [self.send_request(book_msg) for _ in range(100)]
        await asyncio.gather(*tasks)

    def reset_stats(self):
        self.latencies = []
        self.success_count = 0
        self.fail_count = 0

    def report(self, test_name):
        if not self.latencies:
            return
        
        qps = len(self.latencies) / (sum(self.latencies) / 1000) if sum(self.latencies) > 0 else 0
        avg_lat = statistics.mean(self.latencies)
        p99_lat = statistics.quantiles(self.latencies, n=100)[98] if len(self.latencies) > 10 else avg_lat
        
        print(f"--- {test_name} 报告 ---")
        print(f"成功请求: {self.success_count}")
        print(f"失败请求: {self.fail_count}")
        print(f"平均响应时间: {avg_lat:.2f} ms")
        print(f"P99 响应时间: {p99_lat:.2f} ms")
        print(f"预估吞吐量: {len(self.latencies) / (max(self.latencies)/1000):.2f} req/s (单并发视角)")
        print("----------------------------")

async def main():
    tester = StressTester()
    
    # 1. MySQL 注册测试
    start = time.time()
    await tester.test_mysql_load()
    duration = time.time() - start
    tester.report("MySQL 密集型 (Registration)")
    print(f"实际执行耗时: {duration:.2f} s, 综合 QPS: {TOTAL_REQUESTS/duration:.2f}")

    # 2. Redis 查询测试
    start = time.time()
    await tester.test_redis_load()
    duration = time.time() - start
    tester.report("Redis 缓存查询")
    print(f"实际执行耗时: {duration:.2f} s, 综合 QPS: {TOTAL_REQUESTS/duration:.2f}")

    # 3. 分布式锁竞争测试
    await tester.test_high_concurrency_booking()
    tester.report("高并发抢单 (100人抢1位)")

if __name__ == "__main__":
    asyncio.run(main())