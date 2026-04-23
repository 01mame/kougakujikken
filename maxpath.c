#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NODE_NUM 10 /* 総ノード数 */
#define MAX 9999    /* 無限大に相当する数 */

typedef int Matrix[NODE_NUM][NODE_NUM];
typedef int Vector[NODE_NUM];

/* エッジ情報を保持する構造体 */
typedef struct {
    int u;
    int v;
    int bandwidth;
} Edge;

/* エッジを降順でソートするための比較関数 */
static int compare_edges(const void *a, const void *b)
{
    Edge *edge_a = (Edge *)a;
    Edge *edge_b = (Edge *)b;
    return edge_b->bandwidth - edge_a->bandwidth;
}

/* BFSで経路の存在を確認 */
static int path_exists_bfs(const Matrix graph, int src, int dest, Vector path)
{
    int queue[NODE_NUM];
    int queue_head = 0;
    int queue_tail = 0;
    int visited[NODE_NUM];
    int i;

    /* 初期化 */
    for (i = 0; i < NODE_NUM; i++)
    {
        visited[i] = 0;
        path[i] = NODE_NUM;
    }

    /* BFS */
    queue[queue_tail++] = src;
    visited[src] = 1;
    path[src] = src;

    while (queue_head < queue_tail)
    {
        int current = queue[queue_head++];

        if (current == dest)
            return 1;

        for (i = 0; i < NODE_NUM; i++)
        {
            if (!visited[i] && graph[current][i] > 0)
            {
                visited[i] = 1;
                path[i] = current;
                queue[queue_tail++] = i;

                if (i == dest)
                    return 1;
            }
        }
    }

    return 0;
}

/* 最大路を求める関数 */
int maxpath(const Matrix link, int src, int dest, Vector path, Vector bandwidth)
{
    int i, j;
    int num_edges = 0;
    Edge *edges;
    Matrix graph;
    int current_bandwidth;
    int found = 0;

    /* グラフの初期化 */
    for (i = 0; i < NODE_NUM; i++)
    {
        for (j = 0; j < NODE_NUM; j++)
        {
            graph[i][j] = 0;
        }
    }

    /* エッジの抽出（重複を避けるため、i < j のみ） */
    edges = (Edge *)malloc(sizeof(Edge) * NODE_NUM * NODE_NUM);
    for (i = 0; i < NODE_NUM; i++)
    {
        for (j = i + 1; j < NODE_NUM; j++)
        {
            if (link[i][j] > 0 && link[i][j] < MAX)
            {
                edges[num_edges].u = i;
                edges[num_edges].v = j;
                edges[num_edges].bandwidth = link[i][j];
                num_edges++;
            }
        }
    }

    if (num_edges == 0)
    {
        free(edges);
        return 0;
    }

    /* エッジを降順でソート */
    qsort(edges, (size_t)num_edges, sizeof(Edge), compare_edges);

    /* 最大バンド幅のエッジから順に追加していく */
    i = 0;
    while (i < num_edges && !found)
    {
        current_bandwidth = edges[i].bandwidth;

        /* 同じバンド幅を持つ全エッジを追加 */
        while (i < num_edges && edges[i].bandwidth == current_bandwidth)
        {
            int u = edges[i].u;
            int v = edges[i].v;
            graph[u][v] = 1;
            graph[v][u] = 1;
            i++;
        }

        /* 経路の存在を確認 */
        if (path_exists_bfs(graph, src, dest, path))
        {
            /* 経路が見つかった、バンド幅を記録 */
            bandwidth[src] = current_bandwidth;
            found = 1;
        }
    }

    free(edges);
    return found;
}

/* 最大路を出力 */
void print_maxpath(int src, int dest, const Vector path, int max_bandwidth)
{
    int i;

    printf("%d <- ", dest);
    i = dest;
    for (i = path[i]; i != src; i = path[i])
    {
        printf("%d <- ", i);
    }
    printf("%d\n", src);
    printf("最大バンド幅は %d.\n", max_bandwidth);
}
