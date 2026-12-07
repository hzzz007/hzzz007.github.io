# 祝贺喜 · 作品集（Portfolio）

> 广东工业大学计算机科学与技术专业应届生，方向：以 Python 为核心的 AI Agent / AI 应用开发。
> 本仓库集中存放我的课程设计与个人项目，每个作品包含**可运行源码 + 技术文档 + 在线展示页**。

**🌐 在线作品集：** [https://hzzz007.github.io/](https://hzzz007.github.io/)

---

## 关于我

以 Python 为核心的 AI Agent / AI 应用开发方向应届生，掌握 Prompt、结构化输出、Tool Calling、RAG、记忆、异步任务与模型服务接入。熟练使用 Claude Code、OpenAI Codex、GitHub Copilot、Trae、ChatGPT / DeepSeek 辅助需求拆解、方案设计、编码调试、测试与文档沉淀。能够结合代码审查和自动化测试验证生成结果，并独立完成从原型到部署的业务落地；具备较强的自主学习、知识迁移和复杂问题拆解能力。

## 作品

### 01 · CampusDispatch — 基于 LLM Function Calling 的校园众包智能派单 Agent

独立开发者 · 2026.09 – 2026.12 · 源于净盈利 2,000+ 元的真实校园众包业务

- **在线展示**：[作品详情页](https://hzzz007.github.io/works/01/) ｜ **源码**：[works/01/CampusDispatch](works/01/CampusDispatch/)
- **技术栈**：Python、DeepSeek API、Function Calling、FastAPI、微信小程序
- **核心设计**：让大模型只负责意图识别与自然语言反馈，把计价（1.22 元/km）、15 分钟缓冲的时间冲突检测、贪心匹配全部下沉到确定性 Python 工具，从架构上杜绝大模型计算幻觉
- **成果**：跑通端到端派单闭环，支持多轮补字段与断网 Mock 演示，单笔订单模拟处理耗时降至秒级

### 02 · 全国交通咨询模拟系统（Traffic.exe）

数据结构课程设计 · C 语言 · 2026.11

- **在线展示**：[作品详情页](https://hzzz007.github.io/works/02/) ｜ **源码**：[works/02/Traffic](works/02/Traffic/)
- **技术栈**：C、邻接表、Dijkstra、Bellman-Ford、状态压缩
- **核心设计**：为城市间火车 / 航班网络建图，实现三种决策原则——最快到达、最省钱（Dijkstra），以及把状态压缩为「城市 + 车次」后用反复松弛求解的最少中转；完整处理换乘等待、跨天到达与多趟车串联
- **成果**：15 城市 / 62 条线路的真实数据集，同一路线的三种方案对比直观体现多维权重下的算法取舍

> 更多作品持续更新中。

## 仓库结构

```
├── index.html              GitHub Pages 作品集首页
├── works/
│   ├── 01/                 CampusDispatch
│   │   ├── index.html      作品详情页
│   │   └── CampusDispatch/ 完整源码与演示截图
│   └── 02/                 全国交通咨询模拟系统
│       ├── index.html      作品详情页
│       └── Traffic/        源码、数据文件与 README
└── README.md               本文件
```

## 联系

- **Email**：[3177638154@qq.com](mailto:3177638154@qq.com)
- **GitHub**：[github.com/hzzz007](https://github.com/hzzz007)

© 2026 祝贺喜
