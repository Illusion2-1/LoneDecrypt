# 预测原理

《辐射 76》自 2019 年初起按年度循环使用 52 组 Alpha / Bravo / Charlie 三元组发射码，每周期持续 7 天。

## 输入与输出

- **输入**：秒级 UTC 查询时刻 $t \in [\text{2019-01-01T00:00:00Z},\ \text{10000-01-01T00:00:00Z})$，以及排序并去重后的历史到期观测集合 $\mathcal{H} = \lbrace (e_i, c_i) \rbrace$，其中 $e_i$ 为到期 UTC 时刻，且 $c_i$ 为三组 8 位十进制数字字符串。
- **输出**：预测状态（`Predicted`、`Ambiguous` 或 `NoEvidence`）、候选三元组及票数、各来源年份的匹配区间、被剔除样本、估计重置钟点、置信度分档及历史参考命中率。

## 1. 时间隔离

设目标年份 $Y = \text{year}(t)$。

默认策略（`PastYearsOnly`）在所有计算之前过滤 $\mathcal{H}$，排除满足 $\text{year}(e_i) \ge Y$ 或 $\text{year}(e_i - 7\text{d}) = Y$ 的记录，剩余集合记为 $\mathcal{E}$。后续的重置钟点估计、离群过滤、历法相位统计和年份投票都在 $\mathcal{E}$ 上执行。

## 2. 重置钟点估计与对齐

在 $\mathcal{E}$ 中取到期年份最大的子集（记该年份为 $Y_{\max}$），设 $\text{day}(e_i)$ 为 $e_i$ 当日 UTC 零点（`00:00:00Z`），按三元组 $c$ 收集每条记录的日内 UTC 秒数 $\tau_i = e_i - \text{day}(e_i)$。

当 $Y_{\max}$ 至少包含 3 个互异三元组时执行估计：每个三元组至多投 1 票；若同一三元组在 $Y_{\max}$ 内出现多个不同 $\tau$，该三元组弃权，但仍计入总码组数 $N$。若某个钟点 $\hat{\tau}$ 得票数 $\gt N/2$，则采用 $\hat{\tau}$。

采用 $\hat{\tau}$ 后，将每条观测的到期时刻对齐至距离 $e_i$ 最近的 $\hat{\tau}$ 时刻。令 $a_i = \text{day}(e_i) + \hat{\tau}$，并令 $\delta_i = e_i - a_i$：

$$
\tilde e_i = \begin{cases}
a_i + 1\text{d}, & \delta_i \gt 12\text{h} \\
a_i - 1\text{d}, & \delta_i \lt -12\text{h} \\
e_i, & |\delta_i| = 12\text{h} \\
a_i, & \text{其他情况}
\end{cases}
$$

若无过半数钟点，令 $\tilde e_i = e_i$。对齐后令 $\tilde s_i = \tilde e_i - 7\text{d}$ 作为观测对应的周期起点，记其日内小数部分为 $f_i \in [0, 1)$。

## 3. 环面年内坐标与离群过滤

对每个三元组 $c$ 分别计算。取该三元组在 $\mathcal{E}$ 中首条样本的年内零基积日 $a = \text{doy}(\tilde s_{i_0}) \in \lbrace 0, \dots, 365 \rbrace$ 作为锚点，并定义模 $366$ 展开函数：

$$
\text{wrap}(x) = x - 366 \left\lfloor \frac{x}{366} \right\rfloor
$$

将该三元组的每条样本映射至相对锚点的区间 $[-183, 183)$：

$$
u_i = \text{wrap}\big(\text{doy}(\tilde s_i) + f_i - a + 183\big) - 183
$$

12 月底与 1 月初的跨年样本由此落在同一连续区间内。

按起点年份 $y = \text{year}(\tilde s_i)$ 分组：先计算每年内 $\lbrace u_i \rbrace$ 的中位数 $m_{c,y}$，再对所有年份的 $\lbrace m_{c,y} \rbrace$ 取中位数 $m_c$。两层中位数使每年权重相同，不因某年记录次数多而增加该年权重。

当该三元组在 $\mathcal{E}$ 中至少有 3 个来源年份时，剔除 $|u_i - m_c| \gt 3$（天）的样本，将其记入 `excluded_samples`，保留其余样本记为 $I_c'$。

## 4. 历法相位与条件中位数投射

对年份 $y$，构造 4 位闰年相位码：

$$
\phi(y) = \sum_{k=0}^{3} \mathbf{1}[\text{leap}(y - k)] \cdot 2^k \in \lbrace 0, \dots, 15 \rbrace
$$

其中 $\text{leap}(y)$ 按公历闰年规则判断年份 $y$ 是否为闰年，可区分 2100 年等非闰世纪年。

在保留样本 $I_c'$ 上重新按来源年份求中位数 $m_{c,y}'$，再按 $\phi(y)$ 分组求各相位桶的中位数 $\mu_{c,\phi}$。对目标年份 $Y$：

- 若存在 $\phi(Y)$ 对应的相位桶，取 $\mu_c^{\ast} = \mu_{c,\phi(Y)}$；
- 否则取 $I_c'$ 全部来源年份中位数的中位数作为 $\mu_c^{\ast}$。

将每条保留样本按目标与来源相位中心的差值平移回年内积日坐标：

$$
p_i = \text{wrap}\big(a + u_i + \mu_c^{\ast} - \mu_{c,\phi(y_i)}\big)
$$

设目标年天数为 $L_Y \in \lbrace 365, 366 \rbrace$。若 $\lfloor p_i \rfloor \gt L_Y - 1$（闰年第 366 天落到平年），则日期部分折叠至 $L_Y - 1$（12 月 31 日），日内小数 $p_i - \lfloor p_i \rfloor$ 保持不变。

## 5. 区间匹配与年份投票

将 $p_i$ 换算为秒并四舍五入，得到目标年上的估计起点：

$$
\hat s_i = \text{Jan1}(Y) + \text{round}(p_i \cdot 86400)\text{ s}
$$

若 $\hat s_i \gt t$，令 $\hat s_i \leftarrow \hat s_i - L_Y\text{ d}$ 以处理跨年周期；令 $\hat e_i = \hat s_i + 7\text{d}$，筛选满足 $t \in [\hat s_i, \hat e_i)$ 的样本。

将命中样本按来源年份 $y_i = \text{year}(\tilde s_i)$ 分组：

- 同一来源年份的所有命中样本指向同一三元组时，该年为该三元组投 1 票；
- 同一来源年份命中多个不同三元组时，该年记为冲突并弃权，不计入投票年份数 $V$。

设最高得票为 $v_{\max}$：无命中年份时返回 `NoEvidence`；当 $v_{\max} \gt V / 2$ 时返回 `Predicted` 及对应三元组；其余情况（平票、未过半数或全部命中年份冲突）返回 `Ambiguous`。

## 6. 置信度分档与历史参考命中率

状态为 `Predicted` 时，设获胜三元组为 $c^{\ast}$。对每个无冲突且支持 $c^{\ast}$ 的来源年份，先取该年内各命中样本 $(t - \hat s_i)$ 的中位数，再对各支持年份取中位数，换算为小时数 $\Delta h \in [0, 168)$：

- 低（`Low`）： $\Delta h \lt 12$
- 中（`Medium`）： $12 \le \Delta h \lt 24$
- 高（`High`）： $\Delta h \ge 24$

对于内置档案的 `PastYearsOnly` 查询，程序按上一已结束 ISO 周年的 6 小时网格回测（单一标签样本，2026 年截至快照日期 `2026-11-28`）计算同档参考命中率：

$$
p = \frac{W - \sum_{w=1}^{W} r_w + 0.5}{W + 1}
$$

其中 $W$ 为该档有记录的周数，且 $r_w$ 为第 $w$ 周的误判率，分子加 $0.5$、分母加 $1$ 为 Jeffreys 先验平滑；展示时乘以 $100$ 以百分比表示。参考命中率仅用于展示，不参与投票。
