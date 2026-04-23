#include <stdio.h>

#define NODE_NUM 10 /* 総ノード数 */
#define MAX 9999    /* 無限大に相当する数 */

typedef int Matrix[NODE_NUM][NODE_NUM];
typedef int Vector[NODE_NUM];

int shortest_path(const Matrix graph, int src, int dest, Vector path,
                  Vector dist)
{
    int chk[NODE_NUM];
    int i;

    for (i = 0; i < NODE_NUM; i++)
    {
        dist[i] = MAX;
        chk[i] = 0;
        path[i] = NODE_NUM;
    }

    path[src] = src;
    dist[src] = 0;

    while (1)
    {
        int tmp_node = -1;
        int tmp_dist = MAX;

        for (i = 0; i < NODE_NUM; i++)
        {
            if (!chk[i] && dist[i] < tmp_dist)
            {
                tmp_dist = dist[i];
                tmp_node = i;
            }
        }

        if (tmp_node == -1)
            break;

        chk[tmp_node] = 1;

        if (tmp_node == dest)
            break;

        for (i = 0; i < NODE_NUM; i++)
        {
            if (!chk[i] && graph[tmp_node][i] < MAX)
            {
                if (dist[tmp_node] + graph[tmp_node][i] < dist[i])
                {
                    dist[i] = dist[tmp_node] + graph[tmp_node][i];
                    path[i] = tmp_node;
                }
            }
        }
    }

    return dist[dest] < MAX;
}

void print_shortest_path(int src, int dest, const Vector path,
                         const Vector dist)
{
    int i;

        printf("%d <- ", dest);
    i = dest;
    for (i = path[i]; i != src; i = path[i])
    {
        printf("%d <- ", i);
    }
    printf("%d\n", src);
    printf("最小距離は %d.\n", dist[dest]);
}
