#include <dom_analyzer.h>
#include <debug.h>
#include <cassert>
#include <functional>
#include <algorithm>

/*
 * Lengauer–Tarjan (LT) 支配计算算法简述
 *
 * 基本概念（针对一张以入口 s 为根的控制流图）：
 * - 支配：若结点 d 在所有从 s 到 u 的路径上都出现，则称 d 支配 u。
 * - 直接支配 idom(u)：在所有“严格支配”（不含 u 本身）的结点中，离 u 最近的那个。
 * - DFS 树 T：从 s 做一次 DFS，得到父亲 parent 与 DFS 进入次序 dfn（本文用 0..n-1 的“次序号”表示）。
 * - 半支配 sdom(u)：满足“从某个结点 v 可以走到 u，且路径上除端点外的所有结点 dfn 都大于 dfn(u)”的所有 v 中，dfn
 * 最小者。 直观理解：sdom(u) 是一类“绕过更小 dfn 的点”到达 u 的最早可能起点，它是计算 idom 的关键桥梁。
 *
 * LT 的两条核心公式（以 DFS 序回溯顺序计算）：
 * - sdom(u) = min{ v | v 是 u 的前驱且 dfn(v) < dfn(u) } 与 { sdom(eval(p)) | p 是 u 的前驱且 dfn(p) > dfn(u) }
 * 的最小者。 其中 eval/Link 由并查集维护，用于在“沿 DFS 树向上压缩”的同时，记录路径上的“最小祖先”。
 * - idom(u) = ( sdom(u) == sdom(eval(u)) ? sdom(u) : idom(eval(u)) )，并最终做一遍链压缩。
 *
 * 算法主流程：
 * 1) 从虚拟源（连接所有入口）出发做 DFS：分配 dfn，记录 parent，并建立 work 数组映射（block <-> dfn）。
 * 2) 自底向上（逆 DFS 序）遍历每个结点 u：
 *    - 用上一行公式合并“前驱中更小 dfn 候选”与“经由非树边的候选（通过 eval(p) 转为半支配者域）”，得到 sdom(u)。
 *    - 将 u Link 到其 parent，并把 u 插入 parent 的“半支配孩子集合”中，便于下一步求 idom。
 *    - 处理 parent 的半支配孩子集合：依据 sdom(mn[v]) 是否等于 parent 来判定 idom(v) 为 parent 或 mn[v]。
 * 3) 再做一次按 DFS 序的“idom 链压缩”，得到最终的直接支配者数组 imm_dom。
 * 4) 用 imm_dom 构建支配树 dom_tree；随后按每条边 u->v，沿着 idom 链把 v 加入从 u 到 idom(v) 之间结点的支配边界
 * dom_frontier。
 *
 * 备注：当 reverse=true 时，构造反图并以“所有出口”的虚拟源进行同样流程，即可计算“后支配”（post-dominator）。
 *
 * 本实现保留了上述流程的变量与骨架，并在若干关键点设置了 TODO，引导你补完 Eval/Link、DF 等细节。
 */

using namespace std;

DomAnalyzer::DomAnalyzer() {}

void DomAnalyzer::solve(const vector<vector<int>>& graph, const vector<int>& entry_points, bool reverse)
{
    int node_count = graph.size();

    int                 virtual_source = node_count;
    vector<vector<int>> working_graph;

    if (!reverse)
    {
        working_graph = graph;
        working_graph.push_back(vector<int>());
        for (int entry : entry_points) working_graph[virtual_source].push_back(entry);
    }
    else
    {
        working_graph.resize(node_count + 1);
        for (int u = 0; u < node_count; ++u)
            for (int v : graph[u]) working_graph[v].push_back(u);

        working_graph.push_back(vector<int>());
        for (int exit : entry_points) working_graph[virtual_source].push_back(exit);
    }

    build(working_graph, node_count + 1, virtual_source, entry_points);
}

void DomAnalyzer::build(
    const vector<vector<int>>& working_graph, int node_count, int virtual_source, const std::vector<int>& entry_points)
{
    (void)entry_points;
    vector<vector<int>> backward_edges(node_count);
    for (int u = 0; u < node_count; ++u)
        for (int v : working_graph[u]) backward_edges[v].push_back(u);

    dom_tree.clear();
    dom_tree.resize(node_count);
    dom_frontier.clear();
    dom_frontier.resize(node_count);
    imm_dom.clear();
    imm_dom.resize(node_count);

    int                 dfs_count = -1;
    vector<int>         block_to_dfs(node_count, -1), dfs_to_block(node_count, virtual_source);
    vector<int>         parent(node_count, -1);
    vector<int>         semi_dom(node_count);
    vector<int>         dsu_parent(node_count), min_ancestor(node_count);
    vector<vector<int>> semi_children(node_count);

    for (int i = 0; i < node_count; ++i)
    {
        dsu_parent[i]   = i;
        min_ancestor[i] = i;
        semi_dom[i]     = i;
    }

    function<void(int)> dfs = [&](int block) {
        block_to_dfs[block]     = ++dfs_count;
        dfs_to_block[dfs_count] = block;
        semi_dom[block]         = block;
        for (int next : working_graph[block])
            if (block_to_dfs[next] == -1)
            {
                parent[next] = block;
                dfs(next);
            }
    };
    parent[virtual_source] = virtual_source;
    dfs(virtual_source);

    auto cmpSemi = [&](int lhs, int rhs) -> bool {
        return block_to_dfs[semi_dom[lhs]] < block_to_dfs[semi_dom[rhs]];
    };

    function<int(int)> dsu_find = [&](int u) -> int {
        int parent_node = dsu_parent[u];
        if (parent_node == u) return u;
        int root = dsu_find(parent_node);
        if (cmpSemi(min_ancestor[parent_node], min_ancestor[u])) min_ancestor[u] = min_ancestor[parent_node];
        dsu_parent[u] = root;
        return root;
    };

    auto dsu_query = [&](int u) -> int {
        dsu_find(u);
        return min_ancestor[u];
    };

    // TODO(Lab 4): 逆 DFS 序回溯半支配与 idom 计算
    // 指引：
    // 1) 逆序遍历 dfs_id = dfs_count..1：令 curr = dfs_to_block[dfs_id]
    //    - 根据 LT 公式合并两类候选：
    //      a) 所有 pred->curr 且 dfn(pred) < dfn(curr) 的 pred
    //      b) 所有 pred->curr 且 dfn(pred) > dfn(curr) 的 sdom(eval(pred))
    //    取上述候选的 dfn 最小者作为 semi_dom[curr]
    // 2) Link(curr, parent[curr])：并查集父指向 parent[curr]，维护 min_ancestor
    //    将 curr 放入 semi_children[sdom[curr]]，以备下一步对 parent 的半支配孩子集合进行处理
    // 3) 对 parent[curr] 的半支配孩子集合中的每个 child：
    //      若 sdom(mn[child]) == parent[curr] 则 imm_dom[child] = parent[curr]
    //      否则 imm_dom[child] = mn[child]
    //    然后清空该集合（以免重复处理）
    // 注意：eval/Link 的细节由上方 dsu_find/self 与 dsu_parent/min_ancestor 完成
    for (int dfs_id = dfs_count; dfs_id >= 1; --dfs_id)
    {
        int curr = dfs_to_block[dfs_id];
        if (curr == virtual_source) continue;

        for (int pred : backward_edges[curr])
        {
            if (block_to_dfs[pred] == -1) continue;
            int candidate = pred;
            if (block_to_dfs[pred] > block_to_dfs[curr])
            {
                int eval_node = dsu_query(pred);
                candidate     = semi_dom[eval_node];
            }

            if (block_to_dfs[semi_dom[curr]] > block_to_dfs[candidate]) semi_dom[curr] = candidate;
        }

        semi_children[semi_dom[curr]].push_back(curr);
        dsu_parent[curr]   = parent[curr];
        min_ancestor[curr] = curr;

        int parent_block = parent[curr];
        if (parent_block < 0) parent_block = curr;

        for (int child : semi_children[parent_block])
        {
            int u = dsu_query(child);
            if (semi_dom[u] == semi_dom[child])
                imm_dom[child] = parent_block;
            else
                imm_dom[child] = u;
        }

        semi_children[parent_block].clear();
    }

    // 直接支配者 idom 链压缩
    for (int dfs_id = 1; dfs_id <= dfs_count; ++dfs_id)
    {
        int curr = dfs_to_block[dfs_id];
        if (imm_dom[curr] != semi_dom[curr]) imm_dom[curr] = imm_dom[imm_dom[curr]];
    }

    // 构建支配树（以 idom 为树边）
    imm_dom[virtual_source] = virtual_source;
    for (int i = 0; i < node_count; ++i)
    {
        if (block_to_dfs[i] == -1 || i == virtual_source) continue;
        if (imm_dom[i] == virtual_source || imm_dom[i] == i)
        {
            imm_dom[i] = i;
            continue;
        }
        dom_tree[imm_dom[i]].push_back(i);
    }

    dom_tree.resize(virtual_source);
    dom_frontier.resize(virtual_source);
    imm_dom.resize(virtual_source);

    // 在支配树构建完成后，你还需要从里面移除本来并不存在的虚拟源节点
    // 同时，需要注意设置移除了虚拟源节点后的入口节点的支配者
    for (auto& children : dom_tree)
    {
        children.erase(std::remove(children.begin(), children.end(), virtual_source), children.end());
    }

    // TODO(Lab 4): 构建支配边界
    for (int block = 0; block < virtual_source; ++block)
    {
        if (block_to_dfs[block] == -1) continue;
        for (int succ : working_graph[block])
        {
            if (succ >= virtual_source || block_to_dfs[succ] == -1) continue;
            int runner = block;
            while (runner != imm_dom[succ])
            {
                dom_frontier[runner].insert(succ);
                if (runner == imm_dom[runner]) break;
                runner = imm_dom[runner];
            }
        }
    }
}

void DomAnalyzer::clear()
{
    dom_tree.clear();
    dom_frontier.clear();
    imm_dom.clear();
}
