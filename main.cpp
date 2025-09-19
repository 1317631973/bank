/**
 * 银行业务模拟系统
 * 核心代码
 * **学生版**
 * **需要补充基础代码**
 */

#include <cstdlib>
#include <ctime>
#include <iostream>
#include <cstring>
using namespace std;

#define NUM_WINDOWS 4
#define SIMULATION_DURATION 510
#define MIN_SERVICE_TIME 15
#define MAX_SERVICE_TIME 30
#define MAX_ARRIVAL_INTERVAL 30

typedef struct Customer {
    int id;
    int arrival_time;
    int service_time;
} Customer, ElemType; //创建顾客的结构体，包含ID，到达离开时间等数据

typedef struct Node{
    Customer data;  // 存储Customer类型的数据
    Node* next;     //指向下一个Node的指针
} Node;

typedef struct Queue{
    Node* head;  // 指向队列头部的指针
    Node* tail;  // 指向队列尾部的指针
    int size;    // 队列的大小
} Queue;

typedef struct Window {
    int cur_remaining_service_time; // 当前正在办理业务的客户的剩余服务时长
    int remaining_service_time; // 总剩余服务时长
    int total_wait_time; // 统计该服务窗口所有顾客的等待时长
    Queue queue; // 服务窗口队列
} Window;

typedef struct Bank {
    string open_time = "8:30", close_time = "17:00"; // 银行上下班时间
    Window windows[NUM_WINDOWS]; // 几个服务窗口
    Queue customer_queue; // 已生成的顾客队列
    int num_to_service; // 需要服务的总人数
} Bank;

/**
 * 初始化队列
 * @param queue 指向队列的指针
 */
void initQueue(Queue* queue)
{
    queue->head = NULL;// 队列的头指针指向空
    queue->tail = NULL;// 队列的尾指针指向空
    queue->size = 0;   // 队列的大小初始化为0
}

/**
 * 获取队列头部元素的数据
 * @param queue 指向队列的指针
 * @return 返回头部元素的Customer类型数据
 */
Customer getQueueHead(Queue* queue)
{
    if (queue->head != NULL) // 如果队列头指针不为空
    {
        return queue->head->data; // 返回头部元素的数据
    }
    else // 如果队列为空
    {
        return {0,0,0}; // 返回一个空的Customer数据，可以根据实际需要进行修改
    }
}

/**
 * 将元素入队列
 * @param queue 指向队列的指针
 * @param data 要入队列的元素
 */
void enqueue(Queue* queue, ElemType data)
{
    Node* newNode = new Node();// 创建一个新节点
    newNode->data = data;// 设置新节点的数据为传入的数据
    newNode->next = NULL;// 初始化新节点的下一个节点指针为空
    if (queue->head == NULL) // 如果队列为空
    {
        queue->head = newNode;// 头指针指向新节点
    }
    else
    {
        queue->tail->next = newNode; // 当前尾节点的下一个节点指向新节点
    }
    queue->tail = newNode; // 队列的尾指针指向新节点
    queue->size++; // 队列的大小增加
}

int genRand(int min, int max)
{// 生成[min, max]的随机整数
    return (rand() % (max - min + 1)) + min;
}

/**
 * 将队列头部元素出队列
 * @param queue 指向队列的指针
 */
void dequeue(Queue* queue)
{
    if (queue->head == NULL){
        cout << "队列为空" << endl;
        return;
    }
    Node* temp = queue->head;  // 保存头节点的指针
    queue->head = queue->head->next;  // 头指针指向下一个节点
    if (queue->head == NULL) // 队列已经为空
        queue->tail = NULL;  // 尾指针也指向空
    delete temp;  // 释放被出队列的节点内存
    queue->size--;  // 队列大小减少
}

int convertToDigitalTime(string timeStr) {//时间转化函数,字符转化数字时间(分钟)
    int hours = stoi(timeStr.substr(0, timeStr.find(':')));
    int minutes = stoi(timeStr.substr(timeStr.find(':') + 1));
    return hours*60 + minutes;
}

string convertToTimeString(int minutes) {
    int hour = minutes / 60;
    int minute = minutes % 60;

    hour = (hour + 8) % 24; // 将小时数转换为0-23范围内

    char time[6]; // 分配内存 HH:MM\0 五个字符加一个null终止符
    sprintf(time, "%02d:%02d", hour, minute);// 格式化输出时间到字符数组

    return time;
}

void genCustomers(Bank* bank)
{
    int arrival_times = 0;
    bank->open_time = "8:30";
    bank->close_time = "17:00";
    int service_duration = convertToDigitalTime(bank->close_time) - convertToDigitalTime(bank->open_time); // 银行开门总时长
    for(int i=0;i<100;i++){
        Customer customer = {
                i,
                genRand(0, MAX_ARRIVAL_INTERVAL)+arrival_times, // 到达时刻
                genRand(MIN_SERVICE_TIME, MAX_SERVICE_TIME),// 服务时间
        }; // 生成新顾客
        arrival_times = customer.arrival_time;
        if (arrival_times >SIMULATION_DURATION )
            break;
        else
            enqueue(&bank->customer_queue, customer); // 将生成的顾客入队
        cout << "Customer " << customer.id << " Arrived at " <<convertToTimeString(customer.arrival_time)<< " Estimated Service Time is " << customer.service_time <<"minutes"<< endl;
    }}

void OpenForDay(Bank* bank)
{ // 初始化函数
    bank->open_time = "8:30";
    bank->close_time = "17:00";
    for (int i = 0; i < NUM_WINDOWS; ++i) { // 初始化服务窗口
        bank->windows[i].cur_remaining_service_time = 0;
        bank->windows[i].remaining_service_time = 0;
        bank->windows[i].total_wait_time = 0;
        initQueue(&bank->windows[i].queue); // 初始化服务窗口队列
    }
    initQueue(&bank->customer_queue); // 初始化已生成的顾客队列
    bank->num_to_service = 0; // 已服务的顾客数设为0
    genCustomers(bank);
}

void EventDriven(Bank* bank, Customer* cur_customer, int now)
{
    // 找到最短服务窗口队列
    int min = 0;
    for (int i = 0; i < NUM_WINDOWS; ++i) {
        if (bank->windows[i].queue.size < bank->windows[min].queue.size) {
            min = i;
        }
    }
    // 顾客入队
    enqueue(&bank->windows[min].queue, *cur_customer);
    bank->num_to_service += 1; // 总顾客数+1
    // 统计时长
    if (bank->windows[min].remaining_service_time > 0) { // 1. 统计等待时长；要考虑到每个人的等待时长，所以要累加剩余服务时长
        bank->windows[min].total_wait_time += bank->windows[min].remaining_service_time;
    }
    bank->windows[min].total_wait_time += cur_customer->service_time; // 2. 统计服务时长
    if (bank->windows[min].remaining_service_time == 0) {
        bank->windows[min].cur_remaining_service_time = cur_customer->service_time; // 3. 总剩余服务时长为0，说明该客户为当前队列“第一个”客户
    }
    bank->windows[min].remaining_service_time += cur_customer->service_time; // 4. 刷新该队列的剩余服务时长
}

void printStatus(Bank *bank, int now)
{ // 打印当前队列状态
    cout << "=====CLOCK[" << convertToTimeString(now)<< "]=====" << endl;
    for (int i = 0; i < NUM_WINDOWS; ++i) {// 遍历每个窗口
        Node* p = bank->windows[i].queue.head;  // 获取窗口对应的队列的头指针
        cout << "Queue[" << i << "] ";
        while (p != NULL) { // 遍历队列中的每个节点
            cout << p->data.id << " ";// 输出每个节点的id
            p = p->next;// 指针移动到下一个节点
        }
        cout << "[TAIL]" << endl; // 输出队列尾部标识
    }
}


void Clock(Bank* bank)
{   bank->open_time = "8:30";
    bank->close_time = "17:00";
    int service_duration = convertToDigitalTime(bank->close_time) - convertToDigitalTime(bank->open_time); // 银行开门总时长
    for (int now = 0; now < service_duration + 1; ++now) { // 时间流逝
        for (int i = 0; i < NUM_WINDOWS; ++i) { // 时间流逝，每个窗口的剩余服务时长-1
            if (bank->windows[i].remaining_service_time > 0) { // 若不满足条件，则该服务窗口队列已为空
                bank->windows[i].remaining_service_time -= 1;
                bank->windows[i].cur_remaining_service_time -= 1;
                if (bank->windows[i].cur_remaining_service_time == 0) { // 减1之后等于0，说明顾客该走了
                    dequeue(&bank->windows[i].queue);
                    if (bank->windows[i].queue.size != 0)
                    { // 窗口队列不为0，继续办理下一个客户
                        Customer cur_customer = getQueueHead(&bank->windows[i].queue);
                        bank->windows[i].cur_remaining_service_time = cur_customer.service_time;
                        EventDriven(bank, &cur_customer, now);
                        dequeue(&bank->customer_queue);
                    }
                }
            }
            if (bank->customer_queue.size > 0) { // 如果还有剩余顾客
                Customer cur_customer = getQueueHead(&bank->customer_queue); // 先取队头顾客，查看该顾客是否已经到达
                if (cur_customer.arrival_time == now) { // 该顾客已到达
                    EventDriven(bank, &cur_customer, now);
                    dequeue(&bank->customer_queue);
                }
            }
        }
        printStatus(bank, now);
    }
}

double CloseForDay(Bank* bank)
{ // 计算客户平均逗留时长
    double total_time = 0;
    for (int i = 0; i < NUM_WINDOWS; ++i) {
        total_time += bank->windows[i].total_wait_time;
    }
    return total_time / bank->num_to_service; // 假设关门时没有办理完成的顾客继续办理直到完成
}

void setSeed(int seed = -1)
{// -1可以代表使用时间作为随机种子
    if (seed == -1) {
        srand(time(NULL));
    } else {
        srand(seed);
    }
}

int main()
{
    setSeed(2023);
    Bank bank;
    OpenForDay(&bank); // 开门
    Clock(&bank); // 时间流逝 -> 事件驱动
    cout << "Average Staying Time per Customer: " << CloseForDay(&bank) << endl; // 关门
    return 0;
}