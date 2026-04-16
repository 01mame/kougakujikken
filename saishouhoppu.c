#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define NODE_NUM 10
#define MAX 9999
#define NUM_HOPS_DEFAULT 10 /* n回前の通信を開放（デフォルト） */
#define NUM_CALLS 10000     /* シミュレーション回数 */

#define FLAG 1 /* Dijkstraのテストの場合は0に、シミュレーション評価を行う場合は1にする */

int random_int(int min, int max)
{
    return min + rand() % (max - min + 1);
}

/* 経路を配列に変換 */
int get_route(int dest, int src, int path[], int route[])
{
    int len = 0;
    int cur = dest;

    while (cur != src && cur != -1 && len < NODE_NUM)
    {
        route[len++] = cur;
        cur = path[cur];
    }

    if (cur == -1)
        return -1;

    route[len++] = src;
    return len;
}

int main(void)
{
    int hop_cost[NODE_NUM][NODE_NUM];
    int bandwidth[NODE_NUM][NODE_NUM];
    int dist[NODE_NUM];
    int path[NODE_NUM];
    int used[NODE_NUM];
    int src, dest;
    int a, b, c, d;
    int i, j;
    FILE *fp;
    int call_count, success_count, fail_count;

    /* ホップコスト行列の作成（最小ホップ経路用） */
    for (i = 0; i < NODE_NUM; i++)
    {
        for (j = 0; j < NODE_NUM; j++)
        {
            hop_cost[i][j] = (i == j) ? 0 : MAX;
            bandwidth[i][j] = 0;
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
        if (a >= 0 && a < NODE_NUM && b >= 0 && b < NODE_NUM)
        {
            hop_cost[a][b] = 1;
            hop_cost[b][a] = 1;
            bandwidth[a][b] = d; /* リンク容量を初期化 */
            bandwidth[b][a] = d;
        }
    }
    fclose(fp);

    if (FLAG == 0)
    {
        /* テストモード：ランダムに1回実行 */
        srand((unsigned)time(NULL));
        do
        {
            src = random_int(0, NODE_NUM - 1);
            dest = random_int(0, NODE_NUM - 1);
        } while (src == dest);

        /* ダイクストラアルゴリズム */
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
                break;

            used[u] = 1;

            for (j = 0; j < NODE_NUM; j++)
            {
                if (!used[j] && hop_cost[u][j] < MAX)
                {
                    int new_dist = dist[u] + hop_cost[u][j];
                    if (new_dist < dist[j])
                    {
                        dist[j] = new_dist;
                        path[j] = u;
                    }
                }
            }
        }

        printf("src=%d, dest=%d\n", src, dest);
        if (dist[dest] >= MAX)
        {
            printf("node%d から node%d への経路はありません。\n", src, dest);
        }
        else
        {
            printf("最小ホップ経路: ");
            {
                int route[NODE_NUM];
                int len = get_route(dest, src, path, route);

                if (len > 0)
                {
                    for (i = len - 1; i >= 0; i--)
                    {
                        printf("%d", route[i]);
                        if (i > 0)
                            printf(" -> ");
                    }
                }
            }
            printf("\n");
            printf("ホップ数: %d\n", dist[dest]);
        }

        return 0;
    }

    if (FLAG == 1)
    {
        int num_hops = NUM_HOPS_DEFAULT;

        /* シミュレーション評価モード */
        srand((unsigned)time(NULL));

        printf("n回前の通信を開放しますか？ n = ");
        if (scanf("%d", &num_hops) != 1 || num_hops <= 0)
        {
            num_hops = NUM_HOPS_DEFAULT;
            printf("入力が不正だったため n=%d を使用します。\n", num_hops);
        }

        /* n確定後に履歴配列を作り直す */
        {
            struct
            {
                int route[NODE_NUM];
                int route_len;
            } local_history[num_hops];

            for (i = 0; i < num_hops; i++)
            {
                local_history[i].route_len = 0;
            }

            success_count = 0;
            fail_count = 0;

            for (call_count = 0; call_count < NUM_CALLS; call_count++)
            {
                /* ランダムに送受信ノード決定 */
                do
                {
                    src = random_int(0, NODE_NUM - 1);
                    dest = random_int(0, NODE_NUM - 1);
                } while (src == dest);

                /* n回前の通信を開放 */
                if (call_count >= num_hops)
                {
                    int old_idx = (call_count - num_hops) % num_hops;
                    if (local_history[old_idx].route_len > 0)
                    {
                        /* 経路上のリンク容量を1Mbps増加 */
                        for (i = 0; i < local_history[old_idx].route_len - 1; i++)
                        {
                            int from = local_history[old_idx].route[i];
                            int to = local_history[old_idx].route[i + 1];
                            bandwidth[from][to]++;
                            bandwidth[to][from]++;
                        }
                    }
                }
                /* ダイクストラアルゴリズム */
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
                        break;

                    used[u] = 1;

                    for (j = 0; j < NODE_NUM; j++)
                    {
                        if (!used[j] && hop_cost[u][j] < MAX)
                        {
                            int new_dist = dist[u] + hop_cost[u][j];
                            if (new_dist < dist[j])
                            {
                                dist[j] = new_dist;
                                path[j] = u;
                            }
                        }
                    }
                }

                /* 経路上のリンク容量をチェック */
                if (dist[dest] < MAX)
                {
                    int can_establish = 1;
                    int route[NODE_NUM];
                    int route_len = get_route(dest, src, path, route);

                    if (route_len <= 0)
                    {
                        can_establish = 0;
                    }
                    else
                    {
                        /* 経路上のリンク容量をチェック */
                        for (i = 0; i < route_len - 1; i++)
                        {
                            int from = route[i];
                            int to = route[i + 1];
                            if (bandwidth[from][to] <= 0)
                            {
                                can_establish = 0;
                                break;
                            }
                        }
                    }

                    if (can_establish)
                    {
                        /* 経路上のリンク容量を1Mbps減少 */
                        for (i = 0; i < route_len - 1; i++)
                        {
                            int from = route[i];
                            int to = route[i + 1];
                            bandwidth[from][to]--;
                            bandwidth[to][from]--;
                        }
                        success_count++;

                        /* 履歴保存 */
                        int idx = call_count % num_hops;
                        local_history[idx].route_len = route_len;
                        for (i = 0; i < route_len; i++)
                        {
                            local_history[idx].route[i] = route[i];
                        }
                    }
                    else
                    {
                        fail_count++;
                    }
                }
                else
                {
                    fail_count++;
                }
            }
        }

        printf("通信総数: %d\n", NUM_CALLS);
        printf("確立成功: %d\n", success_count);
        printf("確立失敗: %d\n", fail_count);
        printf("呼損率: %.4f\n", (double)fail_count / NUM_CALLS);

        return 0;
    }

    return 0;
}
