const net = require('net');
const express = require('express');
const cors = require('cors');
const path = require('path'); // 新增

const app = express();
app.use(cors());
app.use(express.json());

// --- 新增：让 Node.js 变成网页服务器 ---
// 这一行表示：把当前文件夹里的所有文件（包括 index.html）公开
app.use(express.static(__dirname)); 

// 配置参数
const BRIDGE_PORT = 3000;
const CPP_SERVER_PORT = 8888;
const CPP_SERVER_IP = '127.0.0.1';

// API 转发逻辑 (保持不变)
app.post('/api', (req, res) => {
    const client = new net.Socket();
    client.connect(CPP_SERVER_PORT, CPP_SERVER_IP, () => {
        client.write(JSON.stringify(req.body));
    });

    client.on('data', (data) => {
        try {
            res.json(JSON.parse(data.toString()));
        } catch (e) {
            res.status(500).send({ errno: -1, errmsg: "C++ 响应格式错误" });
        }
        client.destroy();
    });

    client.on('error', (err) => {
        res.status(500).json({ errno: -1, errmsg: "C++ 后端未启动" });
        client.destroy();
    });
});

app.listen(BRIDGE_PORT, () => {
    console.log(`-------------------------------------------`);
    console.log(`🚀 系统已完全启动!`);
    console.log(`🌐 请在浏览器访问: http://localhost:3000/index.html`);
    console.log(`-------------------------------------------`);
});