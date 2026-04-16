#include <stdio.h>
#include <stdlib.h>

#define NODE_NUM 10
#define MAX 9999

int main(void)
{
    int graph[NODE_NUM][NODE_NUM];
    int dist[NODE_NUM];
    int path[NODE_NUM];
    int used[NODE_NUM];
    int src, dest;
    int a, b, c, d;
    int i, j;
    FILE *fp;

    for (i = 0; i < NODE_NUM; i++)
    {
        for (j = 0; j < NODE_NUM; j++)
        {
         graph[i][j] = (i == j) ? 0 : MAX;
        }
    }

    fp = fopen("/home/mameta/jikken/distance.txt", "r");
    if (fp == NULL)
    {
        perror("distance.txtを開けません");
        return 1;
    }

    while (fscanf(fp, "%d %d %d %d", &a, &b, &c, &d) == 4)
    {
        (void)c;
        (void)d;
        if (a >= 0 && a < NODE_NUM && b >= 0 && b < NODE_NUM)
        {
            graph[a][b] = 1;
            graph[b][a] = 1;
        }
    }
    fclose(fp);

    printf("Source Node? (0-%d): ", NODE_NUM - 1);
    if (scanf("%d", &src) != 1 || src < 0 || src >= NODE_NUM)
    {
        fprintf(stderr, "srcが不正です\n");
        return 1;
    }

    printf("Destination Node? (0-%d): ", NODE_NUM - 1);
    if (scanf("%d", &dest) != 1 || dest < 0 || dest >= NODE_NUM)
    {
        fprintf(stderr, "destが不正です\n");
        return 1;
    }

    for (i = 0; i < NODE_NUM; i++)
    {
        dist[i] = MAX;
        path[i] = -1;
        used[i] = 0;
    }
    dist[src] = 0;
    path[src] = src;

    for (i = 0; i < NODE_NUM; i++)
    {
        int u = -1;
        int min_dist = MAX;

        for (j = 0; j < NODE_NUM; j++)
        {
            if (!used[j] && dist[j] < min_dist)
            {
                min_dist = dist[j];
                u = j;
            }
        }

        if (u == -1)
        {
            break;
        }

        used[u] = 1;

        for (j = 0; j < NODE_NUM; j++)
        {
            if (!used[j] && graph[u][j] < MAX)
            {
                int new_dist = dist[u] + graph[u][j];
                if (new_dist < dist[j])
                {
                    dist[j] = new_dist;
                    path[j] = u;
                }
            }
        }
    }

    if (dist[dest] >= MAX)
    {
        printf("node%d から node%d への経路はありません。\n", src, dest);
        return 0;
    }

    {
        int route[NODE_NUM];
        int len = 0;
        int cur = dest;

        while (cur != src && cur != -1 && len < NODE_NUM)
        {
            route[len++] = cur;
            cur = path[cur];
        }

        if (cur == -1)
        {
            printf("経路復元に失敗しました。\n");
            return 1;
        }

        route[len++] = src;

        printf("最小ホップ経路: ");
        for (i = len - 1; i >= 0; i--)
        {
            printf("%d", route[i]);
            if (i > 0)
            {
                printf(" -> ");
            }
        }
        printf("\n");
        printf("ホップ数: %d\n", dist[dest]);
    }

    return 0;
}
