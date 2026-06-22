import socket
import json
import time

# 配置服务器地址和端口
SERVER_IP = '127.0.0.1'
SERVER_PORT = 8888

def send_request(msg_dict):
    """封装发送和接收逻辑"""
    client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    try:
        client.connect((SERVER_IP, SERVER_PORT))
        
        # 将字典转为 JSON 字符串并发送
        send_data = json.dumps(msg_dict)
        print(f"--- 发送消息: {send_data}")
        client.send(send_data.encode('utf-8'))

        # 接收响应
        response = client.recv(1024).decode('utf-8')
        print(f"--- 收到响应: {response}\n")
        return json.loads(response)
    except Exception as e:
        print(f"连接失败: {e}")
    finally:
        client.close()

if __name__ == "__main__":
    # 1. 测试注册 (REG_MSG = 3)
    reg_data = {
        "msgid": 3,
        "name": "ttwevt2isx_test",
        "password": "666"
    }
    res_reg = send_request(reg_data)

    # 2. 测试登录 (LOGIN_MSG = 1)
    login_data = {
        "msgid": 1,
        "name": "ttwevt2isx_test",
        "password": "666"
    }
    res_login = send_request(login_data)
    
    if res_login.get("errno") == 0:
        user_id = res_login["id"]
        
        # 3. 测试查询场地 (QUERY_VENUE_MSG = 5)
        query_data = {
            "msgid": 5,
            "date": "2023-11-12"
        }
        send_request(query_data)

        # 4. 测试预约场地 (BOOK_VENUE_MSG = 7)
        book_data = {
            "msgid": 7,
            "user_id": user_id,
            "venue_id": 1, # 假设库里有ID为1的场地
            "date": "2023-11-12",
            "time_slot": 3 # 假设预约第3时段
        }
        send_request(book_data)
        
        # 5. 再次测试预约同一个场地（模拟冲突测试）
        print("尝试重复预约同一时段...")
        send_request(book_data)
        print(1)