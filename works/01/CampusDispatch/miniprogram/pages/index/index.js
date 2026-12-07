const STAGES = [
  { stage: 'intent', label: '意图' },
  { stage: 'tool_call', label: '工具调用' },
  { stage: 'tool_result', label: '工具返回' },
  { stage: 'reply', label: '回复' },
];

const WELCOME = {
  id: 'welcome',
  role: 'assistant',
  content: '你好，我是 CampusDispatch 派单助手。告诉我里程和期望时间段，我会用确定性工具完成匹配。',
};

function detailText(detail) {
  if (typeof detail === 'string') return detail;
  try {
    return JSON.stringify(detail, null, 2);
  } catch (error) {
    return String(detail);
  }
}

function traceGroups(trace) {
  return STAGES.map(({ stage, label }) => ({
    stage,
    label,
    items: trace
      .filter((item) => item.stage === stage)
      .map((item) => ({
        title: item.title,
        detail: detailText(item.detail),
      })),
  }));
}

Page({
  data: {
    messages: [WELCOME],
    inputValue: '',
    canSend: false,
    loading: false,
    scrollTo: 'msg-0',
    traceGroups: [],
    hasTrace: false,
    traceOpen: false,
    showRunners: false,
    runnersLoading: false,
    runners: [],
  },

  onInput(event) {
    const inputValue = event.detail.value;
    this.setData({
      inputValue,
      canSend: Boolean(inputValue.trim()) && !this.data.loading,
    });
  },

  sendMessage() {
    const message = this.data.inputValue.trim();
    if (!message || this.data.loading) return;

    const history = this.data.messages
      .filter((item) => !item.error && ['user', 'assistant'].includes(item.role))
      .slice(-12)
      .map((item) => ({ role: item.role, content: item.content }));
    const userMessage = {
      id: `user-${Date.now()}`,
      role: 'user',
      content: message,
    };
    const pendingMessages = this.data.messages.concat(userMessage);

    this.setData({
      messages: pendingMessages,
      inputValue: '',
      canSend: false,
      loading: true,
    });
    this.scrollToBottom();

    wx.request({
      url: `${getApp().globalData.baseUrl}/api/chat`,
      method: 'POST',
      header: { 'content-type': 'application/json' },
      timeout: 30000,
      data: { message, history },
      success: (response) => {
        if (response.statusCode < 200 || response.statusCode >= 300) {
          const detail = response.data && response.data.detail;
          this.appendError(detail || `后端返回 ${response.statusCode}`);
          return;
        }
        const payload = response.data || {};
        const assistantMessage = {
          id: `assistant-${Date.now()}`,
          role: 'assistant',
          content: payload.reply || '后端没有返回回复。',
          order: payload.order || null,
        };
        const messages = pendingMessages.concat(assistantMessage);
        const groups = traceGroups(payload.trace || []);
        this.setData(
          {
            messages,
            loading: false,
            traceGroups: groups,
            hasTrace: (payload.trace || []).length > 0,
            traceOpen: true,
          },
          () => this.scrollToBottom()
        );
      },
      fail: (error) => {
        this.appendError(`无法连接后端，请检查 BASE_URL 和服务状态。${error.errMsg || ''}`);
      },
    });
  },

  appendError(detail) {
    const message = {
      id: `error-${Date.now()}`,
      role: 'assistant',
      content: `请求失败：${detail}`,
      error: true,
    };
    this.setData(
      {
        messages: this.data.messages.concat(message),
        loading: false,
        canSend: Boolean(this.data.inputValue.trim()),
      },
      () => this.scrollToBottom()
    );
  },

  scrollToBottom() {
    wx.nextTick(() => {
      this.setData({ scrollTo: `msg-${this.data.messages.length - 1}` });
    });
  },

  toggleTrace() {
    this.setData({ traceOpen: !this.data.traceOpen });
  },

  clearChat() {
    this.setData({
      messages: [WELCOME],
      inputValue: '',
      canSend: false,
      loading: false,
      scrollTo: 'msg-0',
      traceGroups: [],
      hasTrace: false,
      traceOpen: false,
    });
  },

  openRunners() {
    this.setData({ showRunners: true, runnersLoading: true });
    wx.request({
      url: `${getApp().globalData.baseUrl}/api/runners`,
      method: 'GET',
      timeout: 10000,
      success: (response) => {
        if (response.statusCode !== 200 || !Array.isArray(response.data)) {
          wx.showToast({ title: '运力池加载失败', icon: 'none' });
          this.setData({ showRunners: false, runnersLoading: false });
          return;
        }
        const runners = response.data.map((runner) => ({
          ...runner,
          busyText: runner.busy.length
            ? runner.busy
                .map((item) => `${item.start}-${item.end} ${item.label}`)
                .join(' / ')
            : '全天可接',
        }));
        this.setData({ runners, runnersLoading: false });
      },
      fail: () => {
        wx.showToast({ title: '无法连接后端', icon: 'none' });
        this.setData({ showRunners: false, runnersLoading: false });
      },
    });
  },

  closeRunners() {
    this.setData({ showRunners: false });
  },

  noop() {},
});
