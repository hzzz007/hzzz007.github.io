# CampusDispatch

CampusDispatch 是一个「微信小程序 + 本地 Python 后端」的校园运动众包派单原型：大模型只负责理解意图和表达结果，计价、冲突检测与跑手匹配全部由确定性 Python 工具完成。

## 技术栈

- 微信小程序原生 JavaScript / WXML / WXSS
- FastAPI + Uvicorn
- OpenAI Python SDK 兼容接口
- DeepSeek Function Calling（默认模型 `deepseek-flash`）
- 无数据库、无登录、无云开发、无前端框架

## 架构链路

```text
微信小程序 pages/index
        │  POST /api/chat {message, history}
        ▼
FastAPI  /api/chat（无状态）
        │
        ▼
Agent loop ──► DeepSeek Function Calling
        │               │
        │               ├─ parse_dispatch_intent
        │               └─ execute_dispatch
        │
        ▼
backend/tools.py 确定性计价 / 15 分钟缓冲冲突检测 / 贪心匹配
        │
        ▼
{reply, trace, order} ──► 对话气泡 + 四阶段链路日志
```

一次完整请求内部按 OpenAI 规范维护消息：`assistant(tool_calls)` → `role=tool` → 下一次模型调用。跨请求不保存 session，小程序把最近可见对话作为 `history` 回传；用户补充字段后，模型结合历史再次调用工具。

## 演示截图

以下截图来自微信开发者工具模拟器，演示在 Mock 模式下完成，未消耗 API 额度。

### 1. 发送派单需求

![发送派单消息](docs/screenshots/01-dispatch-message.jpg)

### 2. 链路日志：意图识别与工具调用

![意图与工具调用](docs/screenshots/02-intent-toolcall.jpg)

### 3. 链路日志：确定性工具返回

![工具返回](docs/screenshots/03-tool-result.jpg)

### 4. 链路日志：自然语言回复

![回复](docs/screenshots/04-reply.jpg)

### 5. 运力池

![运力池](docs/screenshots/05-runners.jpg)

## 目录

```text
backend/
  agent.py          Agent loop、工具定义、trace
  config.py         .env 与环境变量
  mock_llm.py       无网络时的正则抽取与确定性表达
  server.py         FastAPI 路由
  tools.py          运力池、计价、冲突检测、贪心匹配
  requirements.txt
miniprogram/
  config.js         仅包含 BASE_URL
  pages/index/      单页对话、运力池、链路日志
docs/
  screenshots/      作品集演示截图
.env.example
README.md
```

## 运行步骤

### 1. 启动本地后端

```powershell
pip install -r backend/requirements.txt
Copy-Item .env.example backend/.env
uvicorn backend.server:app --host 0.0.0.0 --port 8000
```

完全离线演示时，把 `backend/.env` 中的 `MOCK` 改为 `1`，或当前终端临时设置：

```powershell
$env:MOCK = "1"
uvicorn backend.server:app --host 0.0.0.0 --port 8000
```

使用真实模型时，在 `backend/.env` 填写：

```dotenv
DEEPSEEK_API_KEY=your_deepseek_key_here
DEEPSEEK_BASE_URL=https://api.deepseek.com
DEEPSEEK_MODEL=deepseek-flash
MOCK=0
```

也兼容 `OPENAI_API_KEY` + DeepSeek `base_url` 的组合。若本机已有兼容中转地址，把 `DEEPSEEK_BASE_URL` 改为该地址即可。密钥只存在于后端环境变量或 `backend/.env`；该文件已加入 `.gitignore`。

健康检查：

```powershell
Invoke-RestMethod http://127.0.0.1:8000/api/health
```

### 2. 配置局域网地址

```powershell
ipconfig
```

找到当前 WLAN 的 IPv4 地址，写入 `miniprogram/config.js`：

```js
const BASE_URL = 'http://<你的局域网IP>:8000';

module.exports = { BASE_URL };
```

该文件不含任何 key/token。当前工作区已填入生成时的 WLAN 地址；网络变化后需要更新。Windows 首次启动服务时如果弹出防火墙提示，请允许专用网络访问。

### 3. 在微信开发者工具运行

1. 打开微信开发者工具，选择「导入项目」。
2. 项目目录选择本仓库的 `miniprogram/`，AppID 使用测试号。
3. 进入「详情 → 本地设置」，勾选「不校验合法域名、web-view（业务域名）、TLS 版本以及 HTTPS 证书」。
4. 编译后先点「运力池」确认 6 名跑手能加载，再发送示例对话。

## 示例对话

### 成功派单

用户：

```text
帮我找个跑手，3 公里，晚上 7 点到 8 点半
```

助手（确定性工具结果）：

```text
已为你匹配跑手林夏（R02）。本次 3 公里，19:00-20:30，
报价 3.66 元，已预留 15 分钟缓冲。
```

链路日志会显示：

```text
[意图]      parse_dispatch_intent  3 km / 19:00 / 20:30
[工具调用]  execute_dispatch
[工具返回]  status=matched, price=3.66, runner=R02
[回复]      基于工具 JSON 生成自然语言反馈
```

### 无可用跑手

用户：

```text
3 公里，17:45 到 18:30
```

助手：

```text
当前时段没有空闲跑手，6 人均与已有安排冲突。
可尝试 18:00-18:45（江屿）或 18:15-19:00（江屿）。
```

工具会返回 `status="no_available_runner"`、冲突原因和最多 3 个建议时段，小程序继续用同一套气泡和 trace 面板展示。

多轮示例：先发「帮我找个跑手，3 公里」，助手追问时间；再发「晚上 7 点到 8 点半」，后端利用前端回传的历史补齐参数并完成派单。

## Mock 降级

`MOCK=1` 或密钥为空时不会改变小程序调用方式：

- `backend/mock_llm.py` 用正则抽取中文里程和时间。
- 缺失字段时返回与真实模式相同的 parse 错误和追问。
- 参数完整后模拟 `parse_dispatch_intent → execute_dispatch`。
- 最终回复只拼接 `dispatch()` 返回的结构化 JSON。

因此断网也能演示成功派单、时间冲突、无可用跑手和多轮补字段。

## 确定性规则

- 报价：`round(distance_km * 1.22, 2)`。
- 冲突：将 `HH:MM` 转为分钟，已有占用前后扩展 `BUFFER_MINUTES = 15`，满足 `request_start < existing_end + buffer and request_end > existing_start - buffer` 即冲突。
- 匹配：仅从无冲突跑手中按 `assigned_orders → assigned_km → id` 升序取第一名。
- 无可选跑手：返回冲突明细和未来 6 小时内最多 3 个建议窗口。
- 最终真实模型回复会核对价格、跑手和时间；关键字段缺失时回退到 Python 生成的确定性文案。

## 简历可写要点

- 设计并实现 DeepSeek Function Calling Agent loop，将「意图解析」和「业务执行」拆成两个工具，并严格回传 `assistant.tool_calls` 与 `role=tool` 消息。
- 将价格、时间缓冲、冲突检测和贪心匹配下沉到无副作用 Python 工具，避免 LLM 参与数值计算。
- 对模型最终文案做关键字段校验，并保留确定性模板兜底，降低价格、跑手和时间幻觉。
- 后端保持无状态，仅依赖前端回传的最近对话完成多轮补字段，便于横向扩展和复现实验。
- 提供与真实 Function Calling 同构的 Mock 路径，断网环境也能完整演示四阶段 Agent trace。

## 已知限制

真机访问 HTTP 局域网地址会受到微信合法域名与 HTTPS 限制；上线需要备案域名 + HTTPS，或改用云函数中转。本项目定位为微信开发者工具模拟器中的本地作品集原型，不包含生产登录、支付、持久化和真实调度。
