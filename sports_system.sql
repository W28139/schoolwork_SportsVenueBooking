CREATE DATABASE IF NOT EXISTS sports_system;
USE sports_system;

-- =========================
-- 1. 用户表
-- =========================
CREATE TABLE IF NOT EXISTS user (
    id INT PRIMARY KEY AUTO_INCREMENT,
    name VARCHAR(50) NOT NULL UNIQUE,
    password VARCHAR(100) NOT NULL,
    role ENUM('user', 'admin') DEFAULT 'user',
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- =========================
-- 2. 场地表
-- =========================
CREATE TABLE IF NOT EXISTS venue (
    id INT PRIMARY KEY AUTO_INCREMENT,
    name VARCHAR(50) NOT NULL,
    type VARCHAR(20) NOT NULL,   -- Badminton / Basketball
    price DECIMAL(10,2) NOT NULL,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- =========================
-- 3. 预约表
-- =========================
CREATE TABLE IF NOT EXISTS reservation (
    id INT PRIMARY KEY AUTO_INCREMENT,

    user_id INT NOT NULL,
    venue_id INT NOT NULL,

    res_date DATE NOT NULL,
    time_slot TINYINT NOT NULL,   -- 用 TINYINT 更省空间

    status TINYINT DEFAULT 0,     -- 0:已预约 1:已取消 2:已完成

    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,

    -- 外键约束
    CONSTRAINT fk_user FOREIGN KEY (user_id) REFERENCES user(id)
        ON DELETE CASCADE ON UPDATE CASCADE,

    CONSTRAINT fk_venue FOREIGN KEY (venue_id) REFERENCES venue(id)
        ON DELETE CASCADE ON UPDATE CASCADE,

    -- 防止重复预约（核心）
    UNIQUE KEY uk_booking (venue_id, res_date, time_slot)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;




-- 初始化几个场地
INSERT INTO venue(name, type, price) VALUES ('1号羽毛球场', 'Badminton', 50.0), ('2号羽毛球场', 'Badminton', 50.0), ('中央篮球场', 'Basketball', 100.0);

--- venue（场馆表）
--- id | name | type | price
---
--- user（用户表）
--- id | name | password | role
---
--- reservation（预约表）
--- id | user_id | venue_id | res_date | time_slot | status
---
---
---
---
---
---
---