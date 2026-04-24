#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define NODE_NUM 10 /* 総ノード数 */
#define MAX 9999    /* 無限大に相当する数 */
#define NUM_CALLS 10000
#define RECOVERY_DELAY_DEFAULT 10
#define FIXED_SEED 1

#define FLAG 1 /* Dijkstraのテストの場合は0に、シミュレーション評価を行う場合は1にする */

typedef int Matrix[NODE_NUM][NODE_NUM];
typedef int Vector[NODE_NUM];

int shortest_path(const Matrix graph, int src, int dest, Vector path,
                  Vector dist);
void print_shortest_path(int src, int dest, const Vector path,
                         const Vector dist);
int maxpath(const Matrix link, int src, int dest, Vector path, Vector bandwidth);
void print_maxpath(int src, int dest, const Vector path, int max_bandwidth);

#ifdef USE_MAXPATH
#define ROUTE_ALGO_NAME "MAXPATH"
#else
#define ROUTE_ALGO_NAME "DIJKSTRA"
#endif

static int route_path(const Matrix graph, const Matrix bandwidth, int src, int dest,
                      Vector path, Vector dist)
{
#ifdef USE_MAXPATH
    (void)graph;
    return maxpath(bandwidth, src, dest, path, dist);
#else
    (void)bandwidth;
    return shortest_path(graph, src, dest, path, dist);
#endif
}

/*距離行列の作成 */
static void init_topology(Matrix graph, Matrix link)
{
    int i;
    int j;

    for (i = 0; i < NODE_NUM; i++)
    {
        for (j = 0; j < NODE_NUM; j++)
        {
            graph[i][j] = MAX;
            link[i][j] = -1;
            if (i == j)
            {
                graph[i][j] = 0;
            }
        }
    }
}

/*距離ファイルの読み込み*/
static int load_distance_file(const char *file_path, Matrix graph,
                              Matrix link)
{
    int a;
    int b;
    int c;
    int d;
    FILE *fp;

    fp = fopen(file_path, "r");
    if (fp == NULL)
    {
        perror("fopen");
        return 0;
    }

    while (fscanf(fp, "%d %d %d %d", &a, &b, &c, &d) != EOF)
    {
        graph[a][b] = c;
        graph[b][a] = c;
        link[a][b] = d;
        link[b][a] = d;
    }
    fclose(fp);

    return 1;
}

/*乱数の生成*/
static int random_int(int min, int max)
{
    return min + rand() % (max - min + 1);
}

/*MAXPATH用: 現在の空き容量を重みとしたリンク行列を作成*/
static void build_available_link(const Matrix link, const Matrix bandwidth,
                                 Matrix available_link)
{
    int i;
    int j;

    for (i = 0; i < NODE_NUM; i++)
    {
        for (j = 0; j < NODE_NUM; j++)
        {
            if (i == j)
            {
                available_link[i][j] = 0;
            }
            else if (link[i][j] < 0)
            {
                available_link[i][j] = -1;
            }
            else
            {
                available_link[i][j] = bandwidth[i][j];
            }
        }
    }
}

/*空き容量のあるリンクだけを残した探索用グラフの作成*/
static void build_available_graph(const Matrix graph, const Matrix bandwidth,
                                  Matrix available_graph)
{
    int i;
    int j;

    for (i = 0; i < NODE_NUM; i++)
    {
        for (j = 0; j < NODE_NUM; j++)
        {
            available_graph[i][j] = graph[i][j];
            if (i != j && bandwidth[i][j] <= 0)
            {
                available_graph[i][j] = MAX;
            }
        }
    }
}

/*シミュレーションの実行*/
void run_simulation(const Matrix graph, const Matrix link, int num_calls,
                    int recovery_delay_default)
{
    int bandwidth[NODE_NUM][NODE_NUM];
    int available_graph[NODE_NUM][NODE_NUM];
    int available_link[NODE_NUM][NODE_NUM];
    int *history_len;
    int (*history_route)[NODE_NUM];
    int reverse_route[NODE_NUM];
    int fail_count;
    int success_count;
    int recovery_delay;
    int sim_time;
    int i, j, k;

    history_len = (int *)calloc((size_t)num_calls, sizeof(int));
    history_route = malloc(sizeof(int[NODE_NUM]) * (size_t)num_calls);

    srand(FIXED_SEED);

    for (i = 0; i < NODE_NUM; i++)
    {
        for (j = 0; j < NODE_NUM; j++)
        {
            bandwidth[i][j] = link[i][j];
        }
    }

    recovery_delay = recovery_delay_default;
    printf("何回目に通信を復旧させるか入力してください (1-%d, デフォルト=%d): ", num_calls,
           recovery_delay_default);
    if (scanf("%d", &recovery_delay) != 1)
    {
        printf("入力が無効です。デフォルト値を使用します。\n");
        recovery_delay = recovery_delay_default;
    }
    if (recovery_delay < 1 || recovery_delay > num_calls)
    {
        printf("入力が範囲外です。デフォルト値を使用します。\n");
        recovery_delay = recovery_delay_default;
    }

    fail_count = 0;
    success_count = 0;

    for (sim_time = 0; sim_time < num_calls; sim_time++)
    {
        int src;  /*始点*/
        int dest; /*終点*/
        int old_idx;
        int can_establish;
        int route_len;
        Vector path;
        Vector dist;

        do
        {
            src = random_int(0, NODE_NUM - 1);
            dest = random_int(0, NODE_NUM - 1);
        } while (src == dest);

        old_idx = sim_time - recovery_delay;
        if (old_idx >= 0 && history_len[old_idx] > 1)
        {
            for (k = 0; k < history_len[old_idx] - 1; k++)
            {
                int u = history_route[old_idx][k];
                int v = history_route[old_idx][k + 1];
                bandwidth[u][v]++;
                bandwidth[v][u]++;
            }
        }

        build_available_graph(graph, bandwidth, available_graph);
        build_available_link(link, bandwidth, available_link);

        if (!route_path(available_graph, available_link, src, dest, path, dist))
        {
            fail_count++;
            history_len[sim_time] = 0;
            continue;
        }

        can_establish = 1;
        j = dest;
        while (j != src)
        {
            if (path[j] == NODE_NUM || bandwidth[j][path[j]] <= 0)
            {
                can_establish = 0;
                break;
            }
            j = path[j];
        }

        if (!can_establish)
        {
            fail_count++;
            history_len[sim_time] = 0;
            continue;
        }

        route_len = 0;
        j = dest;
        while (1)
        {
            reverse_route[route_len++] = j;
            if (j == src)
                break;
            j = path[j];
        }

        history_len[sim_time] = route_len;
        for (k = 0; k < route_len; k++)
        {
            history_route[sim_time][k] = reverse_route[route_len - 1 - k];
        }

        for (k = 0; k < route_len - 1; k++)
        {
            int u = history_route[sim_time][k];
            int v = history_route[sim_time][k + 1];
            bandwidth[u][v]--;
            bandwidth[v][u]--;
        }
        success_count++;
    }

    printf("損失率 = %f\n", fail_count / (double)num_calls);
    printf("成功回数 = %d, 失敗回数 = %d, 合計 = %d\n", success_count, fail_count,
           num_calls);

    free(history_len);
    free(history_route);
}

int main(void)
{
    Matrix graph;
    Matrix link;

    init_topology(graph, link);
    load_distance_file("distance.txt", graph, link);
    printf("使用アルゴリズム: %s\n", ROUTE_ALGO_NAME);
    printf("simulation2 \n");

    if (FLAG == 0)
    {
        int src;
        int dest;
        Vector path;
        Vector dist;

        printf("ノードの始点は？(0-%d)", NODE_NUM - 1);
        fscanf(stdin, "%d", &src);
        printf("ノードの終点は？(0-%d)", NODE_NUM - 1);
        fscanf(stdin, "%d", &dest);

        if (!route_path(graph, link, src, dest, path, dist))
        {
            printf("経路が見つかりませんでした。\n");
            return 0;
        }

#ifdef USE_MAXPATH
        print_maxpath(src, dest, path, dist[src]);
#else
        print_shortest_path(src, dest, path, dist);
#endif
        return 0;
    }

    run_simulation(graph, link, NUM_CALLS, RECOVERY_DELAY_DEFAULT);
    return 0;
}