#include <stdio.h>
#include <limits.h>

#define NODE_NUM 6
#define INF INT_MAX

typedef int Matrix[NODE_NUM][NODE_NUM];
typedef int Vector[NODE_NUM];

// ダイクストラ法：src から dest への最短経路を求める
int dijkstra(const Matrix graph, int src, int dest, Vector dist, Vector parent)
{
    int visited[NODE_NUM];
    int i, j;

    // 初期化
    for (i = 0; i < NODE_NUM; i++)
    {
        dist[i] = INF;
        parent[i] = -1;
        visited[i] = 0;
    }

    dist[src] = 0;
    parent[src] = src;

    // 全ノードを処理
    for (i = 0; i < NODE_NUM; i++)
    {
        // 未訪問のノードで距離が最小のものを探す
        int min_node = -1;
        int min_dist = INF;

        for (j = 0; j < NODE_NUM; j++)
        {
            if (!visited[j] && dist[j] < min_dist)
            {
                min_dist = dist[j];
                min_node = j;
            }
        }

        if (min_node == -1)
            break;

        visited[min_node] = 1;

        // 隣接ノードの距離を更新
        for (j = 0; j < NODE_NUM; j++)
        {
            if (!visited[j] && graph[min_node][j] < INF)
            {
                if (dist[min_node] + graph[min_node][j] < dist[j])
                {
                    dist[j] = dist[min_node] + graph[min_node][j];
                    parent[j] = min_node;
                }
            }
        }
    }

    return dist[dest] < INF;
}

// 経路を出力
void print_path(int src, int dest, const Vector parent)
{
    Vector path;
    int count = 0, i;

    // 経路を逆向きで記録
    i = dest;
    while (i != src)
    {
        path[count++] = i;
        i = parent[i];
    }
    path[count++] = src;

    // 順向きで出力
    printf("経路: ");
    for (i = count - 1; i >= 0; i--)
    {
        printf("%d", path[i]);
        if (i > 0)
            printf(" -> ");
    }
    printf("\n");
}

int main(void)
{
    // グラフの隣接行列 (INF = 辺なし)
    Matrix graph = {
        {0, 4, INF, 2, INF, INF},
        {4, 0, 1, 1, INF, INF},
        {INF, 1, 0, INF, 3, 5},
        {2, 1, INF, 0, 1, INF},
        {INF, INF, 3, 1, 0, 2},
        {INF, INF, 5, INF, 2, 0}
    };

    Vector dist, parent;
    int src = 0, dest = 5;

    if (dijkstra(graph, src, dest, dist, parent))
    {
        printf("最短距離（%d -> %d）: %d\n", src, dest, dist[dest]);
        print_path(src, dest, parent);
        printf("\nすべてのノードへの最短距離:\n");
        for (int i = 0; i < NODE_NUM; i++)
        {
            if (dist[i] < INF)
                printf("ノード %d: %d\n", i, dist[i]);
            else
                printf("ノード %d: 到達不可\n", i);
        }
    }
    else
    {
        printf("経路が存在しません\n");
    }

    return 0;
}
