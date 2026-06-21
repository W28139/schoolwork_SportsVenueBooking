CREATE DATABASE IF NOT EXISTS sports_system;
USE sports_system;

-- 1. 用户表
CREATE TABLE IF NOT EXISTS user (
    id INT PRIMARY KEY AUTO_INCREMENT,
    name VARCHAR(50) NOT NULL UNIQUE,
    password VARCHAR(50) NOT NULL,
    role ENUM('user', 'admin') DEFAULT 'user'
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 2. 场地表
CREATE TABLE IF NOT EXISTS venue (
    id INT PRIMARY KEY AUTO_INCREMENT,
    name VARCHAR(50) NOT NULL,
    type VARCHAR(20) NOT NULL, -- 如：Badminton, Basketball
    price DECIMAL(10, 2) NOT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 3. 预约记录表
CREATE TABLE IF NOT EXISTS reservation (
    id INT PRIMARY KEY AUTO_INCREMENT,
    user_id INT NOT NULL,
    venue_id INT NOT NULL,
    res_date DATE NOT NULL,      -- 预约日期
    time_slot INT NOT NULL,      -- 时段：1(9-10), 2(10-11), 3(14-15)...
    status TINYINT DEFAULT 0,    -- 0: 预约成功, 1: 已取消
    
    FOREIGN KEY (user_id) REFERENCES user(id),
    FOREIGN KEY (venue_id) REFERENCES venue(id),
    
    -- 核心：联合唯一索引，防止重复预约
    UNIQUE KEY unique_booking (venue_id, res_date, time_slot)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 初始化几个场地
INSERT INTO venue(name, type, price) VALUES ('1号羽毛球场', 'Badminton', 50.0), ('2号羽毛球场', 'Badminton', 50.0), ('中央篮球场', 'Basketball', 100.0);