#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include <windows.h>

#define MAX_USERS 1000
#define MAX_ROOMS 1000
#define MAX_REQUESTS 1000
#define MAX_NAME_LEN 50
#define MAX_TYPE_LEN 20
#define MAX_DATE_LEN 11
#define MAX_PATH_LEN 100

//现在登录的账号
char Now_User[MAX_NAME_LEN] = "";

//登录状态
int IsUserLogin = 0;

//检测程序文件是否正常读取
int IsDataRunning = 1;

//交易进行状态
int IsTradeCompleted = 0;

//数据库文件路径
char UserData[MAX_PATH_LEN];
char RoomData[MAX_PATH_LEN];
char RequestData[MAX_PATH_LEN];

//用户结构体
typedef struct {
    char username[MAX_NAME_LEN];          //用户名
    char password[MAX_NAME_LEN];          //密码
    char role[20];                        //身份
    double balance;                       //余额默认为0
} User;

//房间预订信息结构体
typedef struct {
    char username[MAX_NAME_LEN];
    char startDate[MAX_DATE_LEN];
    char endDate[MAX_DATE_LEN];
} BookingInfo;

//客房结构体
typedef struct {
    int roomNumber;                       //房间号
    char roomType[MAX_TYPE_LEN];          //房间类型
    double price;                         //房间价格(每天)
    int reservedCount;                    //预订房间的人数
    char bookedBy[MAX_NAME_LEN];          //预订房间的用户
    char startDate[MAX_DATE_LEN];         //预定开始时间
    char endDate[MAX_DATE_LEN];           //预定结束时间
    BookingInfo later_bookedBy[100];      //后续预订信息
    int later_count;                      //后续预订数量
} Room;

//请求结构体
typedef struct {
    int requestNumber;                    //订单号
    char username[MAX_NAME_LEN];          //操作者
    double Top_up;                        //充值金额
    char requestDate[MAX_DATE_LEN];       //请求时间
} Request;

//全局数组
User users[MAX_USERS];
Room rooms[MAX_ROOMS];
Request requests[MAX_REQUESTS];
int user_count = 0;
int room_count = 0;
int request_count = 0;

//函数声明
void System_Initialize();
void System_Initialize_Room();
void Login();
void Register();
void Login_Menu();
void Main_Menu();
void Side_Menu(int order);

//辅助函数
void clear_screen() {
    system("cls");
}

void pause_screen() {
    printf("\n按任意键继续...");
    getchar();
    getchar();
}

//获取当前时间
void GetCurrentDate(char* buffer) {
    time_t now = time(NULL);
    struct tm* ltm = localtime(&now);
    strftime(buffer, MAX_DATE_LEN, "%Y-%m-%d", ltm);
}

//时间处理（天）
int DaysBetweenDates(const char* start, const char* end) {
    struct tm startDate = {0};
    struct tm endDate = {0};
    sscanf(start, "%4d-%2d-%2d", &startDate.tm_year, &startDate.tm_mon, &startDate.tm_mday);
    sscanf(end, "%4d-%2d-%2d", &endDate.tm_year, &endDate.tm_mon, &endDate.tm_mday);
    startDate.tm_year -= 1900;
    endDate.tm_year -= 1900;
    startDate.tm_mon -= 1;
    endDate.tm_mon -= 1;
    time_t start_time = mktime(&startDate);
    time_t end_time = mktime(&endDate);
    double seconds = difftime(end_time, start_time);
    return (int)(seconds / (60 * 60 * 24));
}

//用户数据读取
void Load_Users() {
    FILE* file = fopen(UserData, "r");
    if (!file) return;
    
    char line[256];
    user_count = 0;
    
    while (fgets(line, sizeof(line), file) && user_count < MAX_USERS) {
        char* token;
        char* tokens[4];
        int i = 0;
        
        token = strtok(line, "|\n");
        while (token != NULL && i < 4) {
            tokens[i++] = token;
            token = strtok(NULL, "|\n");
        }
        
        if (i == 4) {
            strcpy(users[user_count].username, tokens[0]);
            strcpy(users[user_count].password, tokens[1]);
            strcpy(users[user_count].role, tokens[2]);
            users[user_count].balance = atof(tokens[3]);
            user_count++;
        }
    }
    
    fclose(file);
}

//用户数据写入
void Save_Users() {
    FILE* file = fopen(UserData, "w");
    if (!file) return;
    
    for (int i = 0; i < user_count; i++) {
        fprintf(file, "%s|%s|%s|%.2lf\n", 
                users[i].username, 
                users[i].password, 
                users[i].role, 
                users[i].balance);
    }
    
    fclose(file);
}

//用户身份读取
char* View_Role() {
    for (int i = 0; i < user_count; i++) {
        if (strcmp(users[i].username, Now_User) == 0) {
            return users[i].role;
        }
    }
    return "None";
}

//用户余额读取
void View_Balance() {
    for (int i = 0; i < user_count; i++) {
        if (strcmp(users[i].username, Now_User) == 0) {
            printf("您的当前余额为: $%.2lf\n", users[i].balance);
            return;
        }
    }
}

//用户余额读取(返回数值参与计算)
double Get_Balance() {
    for (int i = 0; i < user_count; i++) {
        if (strcmp(users[i].username, Now_User) == 0) {
            return users[i].balance;
        }
    }
    return 0.0;
}

//用户折扣查询
double View_Discount(const char* UserRole) {
    if (strcmp(UserRole, "Administrator") == 0) {
        return 0.0;
    } else if (strcmp(UserRole, "VIP member") == 0) {
        return 0.8;
    } else if (strcmp(UserRole, "Ordinary member") == 0) {
        return 1.0;
    }
    return 1.0;
}

//比较预订
int CompareBookings(const BookingInfo* a, const BookingInfo* b) {
    return DaysBetweenDates(a->startDate, "2077-01-01") > DaysBetweenDates(b->startDate, "2077-01-01");
}

//对房间的后续预订信息进行排序
void SortLaterBookings(Room* room) {
    for (int i = 0; i < room->later_count - 1; i++) {
        for (int j = 0; j < room->later_count - i - 1; j++) {
            if (CompareBookings(&room->later_bookedBy[j], &room->later_bookedBy[j + 1])) {
                BookingInfo temp = room->later_bookedBy[j];
                room->later_bookedBy[j] = room->later_bookedBy[j + 1];
                room->later_bookedBy[j + 1] = temp;
            }
        }
    }
}

//房间数据再重载
void AdjustBookings(Room* room) {
    if (room->later_count > 0 && strcmp(room->later_bookedBy[0].startDate, room->startDate) < 0) {
        BookingInfo nextBooking = room->later_bookedBy[0];
        
        //将原来的当前预订信息添加到后续预订列表的末尾
        if (room->later_count < 100) {
            strcpy(room->later_bookedBy[room->later_count].username, room->bookedBy);
            strcpy(room->later_bookedBy[room->later_count].startDate, room->startDate);
            strcpy(room->later_bookedBy[room->later_count].endDate, room->endDate);
            room->later_count++;
        }
        
        //将后续预订的第一个元素移动到当前预订位置
        strcpy(room->bookedBy, nextBooking.username);
        strcpy(room->startDate, nextBooking.startDate);
        strcpy(room->endDate, nextBooking.endDate);
        
        //从后续预订列表中移除已移动的元素
        for (int i = 0; i < room->later_count - 1; i++) {
            room->later_bookedBy[i] = room->later_bookedBy[i + 1];
        }
        room->later_count--;
    }
}

//按房间号排序
int compareRoomsByNumber(const void* a, const void* b) {
    return ((Room*)a)->roomNumber - ((Room*)b)->roomNumber;
}

//房间数据读取
void Load_Rooms() {
    FILE* file = fopen(RoomData, "r");
    if (!file) return;
    
    char line[1024];
    room_count = 0;
    
    while (fgets(line, sizeof(line), file) && room_count < MAX_ROOMS) {
        char* token;
        char* tokens[100];
        int token_count = 0;
        
        token = strtok(line, "|\n");
        while (token != NULL && token_count < 100) {
            tokens[token_count++] = token;
            token = strtok(NULL, "|\n");
        }
        
        if (token_count >= 7) {
            rooms[room_count].roomNumber = atoi(tokens[0]);
            strcpy(rooms[room_count].roomType, tokens[1]);
            rooms[room_count].price = atof(tokens[2]);
            rooms[room_count].reservedCount = atoi(tokens[3]);
            strcpy(rooms[room_count].bookedBy, tokens[4]);
            strcpy(rooms[room_count].startDate, tokens[5]);
            strcpy(rooms[room_count].endDate, tokens[6]);
            
            rooms[room_count].later_count = 0;
            for (int i = 7; i + 2 < token_count; i += 3) {
                if (rooms[room_count].later_count < 100) {
                    strcpy(rooms[room_count].later_bookedBy[rooms[room_count].later_count].username, tokens[i]);
                    strcpy(rooms[room_count].later_bookedBy[rooms[room_count].later_count].startDate, tokens[i+1]);
                    strcpy(rooms[room_count].later_bookedBy[rooms[room_count].later_count].endDate, tokens[i+2]);
                    rooms[room_count].later_count++;
                }
            }
            
            SortLaterBookings(&rooms[room_count]);
            AdjustBookings(&rooms[room_count]);
            SortLaterBookings(&rooms[room_count]);
            
            room_count++;
        }
    }
    
    fclose(file);
    qsort(rooms, room_count, sizeof(Room), compareRoomsByNumber);
}

//房间状态读取
void View_Rooms() {
    printf("%-7s %-9s %-8s %-12s %-12s %-13s %-12s\n", 
           "Room", "Type", "Price", "Reserved", "Booked-By", "Start-Date", "End-Date");
    
    for (int i = 0; i < room_count; i++) {
        printf("%-7d %-9s $%-10.2lf %-11d %-10s %-12s %-12s\n",
               rooms[i].roomNumber,
               rooms[i].roomType,
               rooms[i].price,
               rooms[i].reservedCount,
               rooms[i].bookedBy,
               rooms[i].startDate,
               rooms[i].endDate);
    }
}

//用户房间获取
void View_Booked_Rooms() {
    int hasBookings = 0;
    
    printf("%-7s %-9s %-8s %-12s %-13s %-12s\n", 
           "Room", "Type", "Price", "Booked-By", "Start-Date", "End-Date");
    
    for (int i = 0; i < room_count; i++) {
        //检查当前预订是否属于当前用户
        if (strcmp(rooms[i].bookedBy, Now_User) == 0) {
            hasBookings = 1;
            printf("%-7d %-9s $%-9.2lf %-10s %-12s %-12s\n",
                   rooms[i].roomNumber,
                   rooms[i].roomType,
                   rooms[i].price,
                   rooms[i].bookedBy,
                   rooms[i].startDate,
                   rooms[i].endDate);
        }
        
        //遍历后续预订
        for (int j = 0; j < rooms[i].later_count; j++) {
            if (strcmp(rooms[i].later_bookedBy[j].username, Now_User) == 0) {
                hasBookings = 1;
                printf("%-7d %-9s $%-9.2lf %-10s %-12s %-12s\n",
                       rooms[i].roomNumber,
                       rooms[i].roomType,
                       rooms[i].price,
                       rooms[i].later_bookedBy[j].username,
                       rooms[i].later_bookedBy[j].startDate,
                       rooms[i].later_bookedBy[j].endDate);
            }
        }
    }
    
    if (!hasBookings) {
        printf("您没有预订。\n");
    }
}

//房间数据保存
void Save_Rooms() {
    FILE* file = fopen(RoomData, "w");
    if (!file) return;
    
    for (int i = 0; i < room_count; i++) {
        fprintf(file, "%d|%s|%.2lf|%d|%s|%s|%s",
                rooms[i].roomNumber,
                rooms[i].roomType,
                rooms[i].price,
                rooms[i].reservedCount,
                rooms[i].bookedBy,
                rooms[i].startDate,
                rooms[i].endDate);
        
        for (int j = 0; j < rooms[i].later_count; j++) {
            fprintf(file, "|%s|%s|%s",
                    rooms[i].later_bookedBy[j].username,
                    rooms[i].later_bookedBy[j].startDate,
                    rooms[i].later_bookedBy[j].endDate);
        }
        fprintf(file, "\n");
    }
    
    fclose(file);
}

//请求数据读取
void Load_Requests() {
    FILE* file = fopen(RequestData, "r");
    if (!file) return;
    
    char line[256];
    request_count = 0;
    
    while (fgets(line, sizeof(line), file) && request_count < MAX_REQUESTS) {
        char* token;
        char* tokens[4];
        int i = 0;
        
        token = strtok(line, "|\n");
        while (token != NULL && i < 4) {
            tokens[i++] = token;
            token = strtok(NULL, "|\n");
        }
        
        if (i == 4) {
            requests[request_count].requestNumber = atoi(tokens[0]);
            strcpy(requests[request_count].username, tokens[1]);
            requests[request_count].Top_up = atof(tokens[2]);
            strcpy(requests[request_count].requestDate, tokens[3]);
            request_count++;
        }
    }
    
    fclose(file);
}

//请求数据保存
void Save_Requests() {
    FILE* file = fopen(RequestData, "w");
    if (!file) return;
    
    for (int i = 0; i < request_count; i++) {
        fprintf(file, "%d|%s|%.2lf|%s\n",
                requests[i].requestNumber,
                requests[i].username,
                requests[i].Top_up,
                requests[i].requestDate);
    }
    
    fclose(file);
}

//用户余额充值
void Recharge_Balance() {
    printf("您要充值余额吗 (y/n)? : ");
    char choose;
    scanf(" %c", &choose);
    if (choose != 'y' && choose != 'Y') {
        return;
    }
    
    Load_Requests();
    
    char money[50];
    printf("您要充值多少金额: $");
    scanf("%s", money);
    
    char* endptr;
    double Top_up = strtod(money, &endptr);
    if (*endptr != '\0' || Top_up <= 0) {
        printf("无效的金额。\n");
        return;
    }
    
    //创建充值请求
    Request newRequest;
    newRequest.requestNumber = request_count == 0 ? 1 : requests[request_count-1].requestNumber + 1;
    strcpy(newRequest.username, Now_User);
    newRequest.Top_up = Top_up;
    GetCurrentDate(newRequest.requestDate);
    
    //添加到请求列表
    requests[request_count] = newRequest;
    request_count++;
    
    //写入文件
    Save_Requests();
    IsTradeCompleted = 1;
}

//订房功能
void Book_Room(const char* number) {
    char* endptr;
    long choice = strtol(number, &endptr, 10);
    if (*endptr != '\0' || choice <= 0) {
        printf("无效的房间号。\n");
        return;
    }
    
    Room selectedRoom;
    int found = 0;
    int room_index = -1;
    
    //查找房间
    for (int i = 0; i < room_count; i++) {
        if (rooms[i].roomNumber == choice) {
            selectedRoom = rooms[i];
            room_index = i;
            found = 1;
            break;
        }
    }
    
    if (!found) {
        printf("房间不存在。\n");
        return;
    }
    
    //显示房间已预订的日期
    if (strcmp(selectedRoom.bookedBy, "None") != 0) {
        printf("房间 %d 在以下日期已被预订:\n", selectedRoom.roomNumber);
        printf("从 %s 到 %s\n", selectedRoom.startDate, selectedRoom.endDate);
        for (int i = 0; i < selectedRoom.later_count; i++) {
            printf("从 %s 到 %s\n", 
                   selectedRoom.later_bookedBy[i].startDate,
                   selectedRoom.later_bookedBy[i].endDate);
        }
    }
    
    while (1) {
        char choose;
        printf("您要预订这个房间吗 (y/n)? : ");
        scanf(" %c", &choose);
        if (choose == 'N' || choose == 'n') {
            return;
        } else if (choose == 'Y' || choose == 'y') {
            break;
        }
    }
    
    //获取用户输入的日期
    char startDate[MAX_DATE_LEN], endDate[MAX_DATE_LEN];
    char currentDate[MAX_DATE_LEN];
    GetCurrentDate(currentDate);
    
    printf("输入入住日期 (YYYY-MM-DD): ");
    scanf("%s", startDate);
    printf("输入退房日期 (YYYY-MM-DD): ");
    scanf("%s", endDate);
    
    //检查日期是否有效
    if (strcmp(startDate, endDate) > 0 || 
        strcmp(startDate, currentDate) < 0 ||
        strlen(startDate) != 10 || 
        strlen(endDate) != 10) {
        printf("无效的日期范围或入住日期已过。\n");
        return;
    }
    
    //检查时间冲突
    if (strcmp(selectedRoom.bookedBy, "None") != 0) {
        if (strcmp(startDate, selectedRoom.endDate) <= 0 && 
            strcmp(startDate, selectedRoom.startDate) >= 0) {
            printf("在此期间房间已被预订。\n");
            return;
        }
    }
    
    for (int i = 0; i < selectedRoom.later_count; i++) {
        if (strcmp(startDate, selectedRoom.later_bookedBy[i].endDate) <= 0 && 
            strcmp(endDate, selectedRoom.later_bookedBy[i].startDate) >= 0) {
            printf("在此期间房间已被预订。\n");
            return;
        }
    }
    
    //计算天数和费用
    int days = DaysBetweenDates(startDate, endDate) + 1;
    if (days <= 0) {
        printf("无效的日期范围。\n");
        return;
    }
    
    double totalCost = selectedRoom.price * days * View_Discount(View_Role());
    if (totalCost > Get_Balance()) {
        printf("余额不足。\n");
        printf("需要: $%.2lf\n", totalCost);
        return;
    }
    
    //确认预订
    printf("您将要预订房间 %d 共 %d 天。\n", selectedRoom.roomNumber, days);
    printf("总费用: $%.2lf\n", totalCost);
    char confirm;
    printf("确认预订 (y/n)? : ");
    scanf(" %c", &confirm);
    
    if (confirm == 'y' || confirm == 'Y') {
        //更新用户余额
        double newBalance = Get_Balance() - totalCost;
        for (int i = 0; i < user_count; i++) {
            if (strcmp(users[i].username, Now_User) == 0) {
                users[i].balance = newBalance;
                break;
            }
        }
        Save_Users();
        
        //更新房间预订信息
        if (strcmp(selectedRoom.bookedBy, "None") == 0) {
            strcpy(selectedRoom.bookedBy, Now_User);
            strcpy(selectedRoom.startDate, startDate);
            strcpy(selectedRoom.endDate, endDate);
            selectedRoom.reservedCount++;
        } else {
            if (selectedRoom.later_count < 100) {
                strcpy(selectedRoom.later_bookedBy[selectedRoom.later_count].username, Now_User);
                strcpy(selectedRoom.later_bookedBy[selectedRoom.later_count].startDate, startDate);
                strcpy(selectedRoom.later_bookedBy[selectedRoom.later_count].endDate, endDate);
                selectedRoom.later_count++;
                selectedRoom.reservedCount++;
            }
        }
        
        //更新所有房间信息
        if (room_index != -1) {
            rooms[room_index] = selectedRoom;
        }
        
        Save_Rooms();
        IsTradeCompleted = 1;
    }
}

//退房功能迭代器
int HasLaterBookingByCurrentUser(const Room* room) {
    for (int i = 0; i < room->later_count; i++) {
        if (strcmp(room->later_bookedBy[i].username, Now_User) == 0) {
            return 1;
        }
    }
    return 0;
}

//退房功能
void Cancel_Booking(const char* number) {
    char* endptr;
    long choice = strtol(number, &endptr, 10);
    if (*endptr != '\0' || choice <= 0) {
        printf("无效的房间号。\n");
        return;
    }
    
    Room selectedRoom;
    int found = 0;
    int room_index = -1;
    double refundAmount;
    double penalty;
    double totalled_refund = 0.0;
    double totalled_penalty = 0.0;
    
    //查找房间
    for (int i = 0; i < room_count; i++) {
        if (rooms[i].roomNumber == choice) {
            selectedRoom = rooms[i];
            room_index = i;
            found = 1;
            break;
        }
    }
    
    if (!found) {
        printf("房间不存在。\n");
        return;
    }
    
    int okay = 0;
    char currentDate[MAX_DATE_LEN];
    GetCurrentDate(currentDate);
    
    //检查房间是否由当前用户预订 and 计算退款金额
    while (HasLaterBookingByCurrentUser(&selectedRoom)) {
        for (int i = 0; i < selectedRoom.later_count; i++) {
            if (strcmp(selectedRoom.later_bookedBy[i].username, Now_User) == 0) {
                //计算退款金额
                okay = 1;
                if (strcmp(selectedRoom.later_bookedBy[i].startDate, currentDate) > 0) {
                    int days = DaysBetweenDates(selectedRoom.later_bookedBy[i].startDate, 
                                              selectedRoom.later_bookedBy[i].endDate) + 1;
                    refundAmount = selectedRoom.price * days * View_Discount(View_Role());
                    penalty = refundAmount * 0.1;
                    refundAmount -= penalty;
                } else {
                    int days = DaysBetweenDates(currentDate, selectedRoom.later_bookedBy[i].endDate) + 1;
                    refundAmount = selectedRoom.price * days * View_Discount(View_Role());
                    penalty = refundAmount * 0.1;
                    refundAmount -= penalty;
                }
                
                totalled_refund += refundAmount;
                totalled_penalty += penalty;
                
                //更新用户余额
                double newBalance = Get_Balance() + refundAmount;
                for (int j = 0; j < user_count; j++) {
                    if (strcmp(users[j].username, Now_User) == 0) {
                        users[j].balance = newBalance;
                        break;
                    }
                }
                Save_Users();
                
                //更新房间状态
                for (int j = i; j < selectedRoom.later_count - 1; j++) {
                    selectedRoom.later_bookedBy[j] = selectedRoom.later_bookedBy[j + 1];
                }
                selectedRoom.later_count--;
                selectedRoom.reservedCount--;
                i--; //重新检查当前位置
            }
        }
    }
    
    if (strcmp(selectedRoom.bookedBy, Now_User) == 0) {
        okay = 1;
        //计算退款金额
        if (strcmp(selectedRoom.startDate, currentDate) > 0) {
            int days = DaysBetweenDates(selectedRoom.startDate, selectedRoom.endDate) + 1;
            refundAmount = selectedRoom.price * days * View_Discount(View_Role());
            penalty = refundAmount * 0.1;
            refundAmount -= penalty;
        } else {
            int days = DaysBetweenDates(currentDate, selectedRoom.endDate) + 1;
            refundAmount = selectedRoom.price * days * View_Discount(View_Role());
            penalty = refundAmount * 0.1;
            refundAmount -= penalty;
        }
        
        totalled_refund += refundAmount;
        totalled_penalty += penalty;
        
        //更新用户余额
        double newBalance = Get_Balance() + refundAmount;
        for (int i = 0; i < user_count; i++) {
            if (strcmp(users[i].username, Now_User) == 0) {
                users[i].balance = newBalance;
                break;
            }
        }
        Save_Users();
        
        //更新房间状态
        strcpy(selectedRoom.bookedBy, "None");
        strcpy(selectedRoom.startDate, currentDate);
        strcpy(selectedRoom.endDate, currentDate);
        selectedRoom.reservedCount--;
        
        if (selectedRoom.later_count > 0) {
            strcpy(selectedRoom.bookedBy, selectedRoom.later_bookedBy[0].username);
            strcpy(selectedRoom.startDate, selectedRoom.later_bookedBy[0].startDate);
            strcpy(selectedRoom.endDate, selectedRoom.later_bookedBy[0].endDate);
            
            for (int i = 0; i < selectedRoom.later_count - 1; i++) {
                selectedRoom.later_bookedBy[i] = selectedRoom.later_bookedBy[i + 1];
            }
            selectedRoom.later_count--;
        }
    }
    
    if (!okay) {
        printf("您没有预订这个房间。\n");
        return;
    }
    
    //更新所有房间信息
    if (room_index != -1) {
        rooms[room_index] = selectedRoom;
    }
    
    Save_Rooms();
    IsTradeCompleted = 1;
    printf("取消成功。\n退款金额: $%.2lf (违约金: $%.2lf)\n", totalled_refund, totalled_penalty);
}

//查房功能
void Find_Rooms(int order) {
    if (order == 1) {
        char startDate[MAX_DATE_LEN], endDate[MAX_DATE_LEN];
        char currentDate[MAX_DATE_LEN];
        GetCurrentDate(currentDate);
        
        printf("输入入住日期 (YYYY-MM-DD): ");
        scanf("%s", startDate);
        printf("输入退房日期 (YYYY-MM-DD): ");
        scanf("%s", endDate);
        
        if (strlen(startDate) != 10 || strlen(endDate) != 10 || 
            strcmp(startDate, currentDate) < 0 || strcmp(startDate, endDate) > 0) {
            printf("无效的日期范围。\n开始日期必须在当前日期之后，结束日期必须在开始日期之后。\n");
            return;
        }
        
        int hasAvailableRooms = 0;
        printf("%-7s %-9s %-8s %-12s %-12s %-13s %-12s\n", 
               "Room", "Type", "Price", "Reserved", "Booked-By", "Start-Date", "End-Date");
        
        for (int i = 0; i < room_count; i++) {
            int isAvailable = 1;
            
            //检查当前预订是否冲突
            if (strcmp(rooms[i].bookedBy, "None") != 0) {
                if (!(strcmp(startDate, rooms[i].endDate) > 0 || strcmp(endDate, rooms[i].startDate) < 0)) {
                    isAvailable = 0;
                }
            }
            
            //检查后续预订是否冲突
            for (int j = 0; j < rooms[i].later_count && isAvailable; j++) {
                if (!(strcmp(startDate, rooms[i].later_bookedBy[j].endDate) > 0 || 
                      strcmp(endDate, rooms[i].later_bookedBy[j].startDate) < 0)) {
                    isAvailable = 0;
                    break;
                }
            }
            
            if (isAvailable) {
                hasAvailableRooms = 1;
                printf("%-7d %-9s $%-10.2lf %-11d %-10s %-12s %-12s\n",
                       rooms[i].roomNumber,
                       rooms[i].roomType,
                       rooms[i].price,
                       rooms[i].reservedCount,
                       rooms[i].bookedBy,
                       rooms[i].startDate,
                       rooms[i].endDate);
            }
        }
        
        if (!hasAvailableRooms) {
            printf("指定日期范围内没有可用房间。\n");
        }
    } else if (order == 2) {
        char roomType[MAX_TYPE_LEN];
        printf("输入房间类型（Single, Double, Suite, 等）: ");
        scanf("%s", roomType);
        
        int hasAvailableRooms = 0;
        printf("%-7s %-9s %-8s %-12s %-12s %-13s %-12s\n", 
               "Room", "Type", "Price", "Reserved", "Booked-By", "Start-Date", "End-Date");
        
        for (int i = 0; i < room_count; i++) {
            if (strcmp(rooms[i].roomType, roomType) == 0) {
                hasAvailableRooms = 1;
                printf("%-7d %-9s $%-10.2lf %-11d %-10s %-12s %-12s\n",
                       rooms[i].roomNumber,
                       rooms[i].roomType,
                       rooms[i].price,
                       rooms[i].reservedCount,
                       rooms[i].bookedBy,
                       rooms[i].startDate,
                       rooms[i].endDate);
            }
        }
        
        if (!hasAvailableRooms) {
            printf("没有指定类型的房间。\n");
        }
    } else if (order == 3) {
        char minPrice_str[50], maxPrice_str[50];
        printf("输入最低价格: $");
        scanf("%s", minPrice_str);
        printf("输入最高价格: $");
        scanf("%s", maxPrice_str);
        
        char* endptr1, *endptr2;
        double minPrice = strtod(minPrice_str, &endptr1);
        double maxPrice = strtod(maxPrice_str, &endptr2);
        
        if (*endptr1 != '\0' || *endptr2 != '\0' || minPrice > maxPrice) {
            printf("无效的价格范围。\n最低价格不能高于最高价格。\n");
            return;
        }
        
        int hasAvailableRooms = 0;
        printf("%-7s %-9s %-8s %-12s %-12s %-13s %-12s\n", 
               "Room", "Type", "Price", "Reserved", "Booked-By", "Start-Date", "End-Date");
        
        for (int i = 0; i < room_count; i++) {
            if (rooms[i].price >= minPrice && rooms[i].price <= maxPrice) {
                hasAvailableRooms = 1;
                printf("%-7d %-9s $%-10.2lf %-11d %-10s %-12s %-12s\n",
                       rooms[i].roomNumber,
                       rooms[i].roomType,
                       rooms[i].price,
                       rooms[i].reservedCount,
                       rooms[i].bookedBy,
                       rooms[i].startDate,
                       rooms[i].endDate);
            }
        }
        
        if (!hasAvailableRooms) {
            printf("在指定价格范围内没有找到房间。\n");
        }
    }
}

//用户更改用户名
void Change_Username(const char* newUsername) {
    //检查新用户名是否已存在
    for (int i = 0; i < user_count; i++) {
        if (strcmp(users[i].username, newUsername) == 0) {
            printf("该用户名已存在。\n请选择另一个。\n");
            return;
        }
    }
    
    char oldUsername[MAX_NAME_LEN];
    strcpy(oldUsername, Now_User);
    
    //找到当前用户并更新用户名
    for (int i = 0; i < user_count; i++) {
        if (strcmp(users[i].username, Now_User) == 0) {
            strcpy(users[i].username, newUsername);
            strcpy(Now_User, newUsername);
            break;
        }
    }
    
    Save_Users();
    
    //更新房间数据中的用户名
    for (int i = 0; i < room_count; i++) {
        if (strcmp(rooms[i].bookedBy, oldUsername) == 0) {
            strcpy(rooms[i].bookedBy, newUsername);
        }
        
        for (int j = 0; j < rooms[i].later_count; j++) {
            if (strcmp(rooms[i].later_bookedBy[j].username, oldUsername) == 0) {
                strcpy(rooms[i].later_bookedBy[j].username, newUsername);
            }
        }
    }
    
    Save_Rooms();
    
    //更新请求数据中的用户名
    Load_Requests();
    for (int i = 0; i < request_count; i++) {
        if (strcmp(requests[i].username, oldUsername) == 0) {
            strcpy(requests[i].username, newUsername);
        }
    }
    
    Save_Requests();
    printf("用户名更改成功。\n");
    printf("请重新登录。\n");
    IsUserLogin = 0;
}

//更改密码
void Change_Password(const char* newPassword) {
    for (int i = 0; i < user_count; i++) {
        if (strcmp(users[i].username, Now_User) == 0) {
            strcpy(users[i].password, newPassword);
            break;
        }
    }
    
    Save_Users();
    printf("密码更改成功。\n");
    printf("请重新登录。\n");
    IsUserLogin = 0;
}

//注销账号
void Delete_Account() {
    //从用户数组中移除
    int index = -1;
    for (int i = 0; i < user_count; i++) {
        if (strcmp(users[i].username, Now_User) == 0) {
            index = i;
            break;
        }
    }
    
    if (index != -1) {
        for (int i = index; i < user_count - 1; i++) {
            users[i] = users[i + 1];
        }
        user_count--;
    }
    
    Save_Users();
    
    //移除房间数据中该用户的预订信息
    for (int i = 0; i < room_count; i++) {
        //移除后续预订
        int j = 0;
        while (j < rooms[i].later_count) {
            if (strcmp(rooms[i].later_bookedBy[j].username, Now_User) == 0) {
                for (int k = j; k < rooms[i].later_count - 1; k++) {
                    rooms[i].later_bookedBy[k] = rooms[i].later_bookedBy[k + 1];
                }
                rooms[i].later_count--;
                rooms[i].reservedCount--;
            } else {
                j++;
            }
        }
        
        if (strcmp(rooms[i].bookedBy, Now_User) == 0) {
            strcpy(rooms[i].bookedBy, "None");
            char currentDate[MAX_DATE_LEN];
            GetCurrentDate(currentDate);
            strcpy(rooms[i].startDate, currentDate);
            strcpy(rooms[i].endDate, currentDate);
            rooms[i].reservedCount--;
            
            if (rooms[i].later_count > 0) {
                strcpy(rooms[i].bookedBy, rooms[i].later_bookedBy[0].username);
                strcpy(rooms[i].startDate, rooms[i].later_bookedBy[0].startDate);
                strcpy(rooms[i].endDate, rooms[i].later_bookedBy[0].endDate);
                
                for (int k = 0; k < rooms[i].later_count - 1; k++) {
                    rooms[i].later_bookedBy[k] = rooms[i].later_bookedBy[k + 1];
                }
                rooms[i].later_count--;
            }
        }
    }
    
    Save_Rooms();
    
    //移除请求数据中该用户的请求信息
    Load_Requests();
    int new_count = 0;
    Request temp_requests[MAX_REQUESTS];
    
    for (int i = 0; i < request_count; i++) {
        if (strcmp(requests[i].username, Now_User) != 0) {
            temp_requests[new_count++] = requests[i];
        }
    }
    
    for (int i = 0; i < new_count; i++) {
        requests[i] = temp_requests[i];
    }
    request_count = new_count;
    
    Save_Requests();
    printf("账户删除成功。\n");
    IsUserLogin = 0;
}

//所有用户信息
void View_Users() {
    if (user_count == 0) {
        printf("没有找到用户。\n");
        return;
    }
    
    printf("%-11s %-11s %-16s %-10s\n", "Username", "Password", "Role", "Balance");
    for (int i = 0; i < user_count; i++) {
        printf("%-11s %-11s %-16s $%-9.2lf\n",
               users[i].username,
               users[i].password,
               users[i].role,
               users[i].balance);
    }
}

//管理员功能
//添加房间
void Add_Room() {
    View_Rooms();
    
    Room newRoom;
    char input[50];
    
    printf("输入房间号: ");
    scanf("%s", input);
    
    char* endptr;
    int NewroomNumber = strtol(input, &endptr, 10);
    if (*endptr != '\0' || NewroomNumber <= 0) {
        printf("无效的房间号。\n");
        return;
    }
    
    newRoom.roomNumber = NewroomNumber;
    
    //检查房间号是否已存在
    for (int i = 0; i < room_count; i++) {
        if (rooms[i].roomNumber == newRoom.roomNumber) {
            printf("房间号已存在。请选择另一个。\n");
            return;
        }
    }
    
    printf("输入房间类型 (Single, Double, Suite, 等): ");
    scanf("%s", newRoom.roomType);
    
    printf("输入房间每日价格: ");
    scanf("%s", input);
    
    double NewroomPrice = strtod(input, &endptr);
    if (*endptr != '\0' || NewroomPrice <= 0) {
        printf("无效的价格。\n");
        return;
    }
    
    newRoom.price = NewroomPrice;
    newRoom.reservedCount = 0;
    strcpy(newRoom.bookedBy, "None");
    
    char currentDate[MAX_DATE_LEN];
    GetCurrentDate(currentDate);
    strcpy(newRoom.startDate, currentDate);
    strcpy(newRoom.endDate, currentDate);
    
    newRoom.later_count = 0;
    
    if (room_count < MAX_ROOMS) {
        rooms[room_count] = newRoom;
        room_count++;
    }
    
    Save_Rooms();
    printf("房间添加成功。\n");
}

//删除房间
void Delete_Room() {
    if (room_count == 0) {
        printf("没有找到房间。\n");
        return;
    }
    
    View_Rooms();
    char input[50];
    printf("输入要删除的房间号: ");
    scanf("%s", input);
    
    char* endptr;
    int roomNumber = strtol(input, &endptr, 10);
    if (*endptr != '\0' || roomNumber <= 0) {
        printf("无效的房间号。\n");
        return;
    }
    
    char choose;
    printf("确认 (y/n)? : ");
    scanf(" %c", &choose);
    if (choose != 'Y' && choose != 'y') return;
    
    for (int i = 0; i < room_count; i++) {
        if (rooms[i].roomNumber == roomNumber) {
            for (int j = i; j < room_count - 1; j++) {
                rooms[j] = rooms[j + 1];
            }
            room_count--;
            Save_Rooms();
            printf("房间删除成功。\n");
            return;
        }
    }
    
    printf("房间不存在。\n");
}

//修改房间信息
void Modify_Room() {
    if (room_count == 0) {
        printf("没有找到房间。\n");
        return;
    }
    
    View_Rooms();
    char input[50];
    printf("输入要修改的房间号: ");
    scanf("%s", input);
    
    char* endptr;
    int roomNumber = strtol(input, &endptr, 10);
    if (*endptr != '\0' || roomNumber <= 0) {
        printf("无效的房间号。\n");
        return;
    }
    
    for (int i = 0; i < room_count; i++) {
        if (rooms[i].roomNumber == roomNumber) {
            printf("输入新的房间类型 (Single, Double, Suite, 等): ");
            scanf("%s", rooms[i].roomType);
            
            printf("输入新的房间每日价格: ");
            scanf("%s", input);
            
            double NewroomPrice = strtod(input, &endptr);
            if (*endptr != '\0' || NewroomPrice <= 0) {
                printf("无效的价格。\n");
                return;
            }
            
            rooms[i].price = NewroomPrice;
            Save_Rooms();
            printf("房间信息修改成功。\n");
            return;
        }
    }
    
    printf("房间不存在。\n");
}

//添加用户
void Add_User() {
    View_Users();
    
    User newUser;
    printf("请输入新用户的用户名: ");
    scanf("%s", newUser.username);
    
    //检查用户名是否已存在
    for (int i = 0; i < user_count; i++) {
        if (strcmp(users[i].username, newUser.username) == 0) {
            printf("该用户名已存在。请选择另一个。\n");
            return;
        }
    }
    
    printf("请输入新用户的密码: ");
    scanf("%s", newUser.password);
    
    printf("请输入新用户的身份 (Ordinary member, VIP member, Administrator): ");
    scanf("%s", newUser.role);
    
    if (strcmp(newUser.role, "Ordinary member") != 0 && 
        strcmp(newUser.role, "VIP member") != 0 && 
        strcmp(newUser.role, "Administrator") != 0) {
        printf("无效的身份。请输入有效的身份 (Ordinary member, VIP member, Administrator)。\n");
        return;
    }
    
    char initialBalance_str[50];
    printf("请输入新用户的初始余额: $");
    scanf("%s", initialBalance_str);
    
    char* endptr;
    double initialBalance = strtod(initialBalance_str, &endptr);
    if (*endptr != '\0' || initialBalance < 0.0) {
        printf("初始余额不能为负数。\n");
        return;
    }
    
    newUser.balance = initialBalance;
    
    if (user_count < MAX_USERS) {
        users[user_count] = newUser;
        user_count++;
    }
    
    Save_Users();
    printf("新用户 %s 已成功添加。\n", newUser.username);
}

//删除用户
void Delete_User() {
    View_Users();
    
    char targetUsername[MAX_NAME_LEN];
    printf("请输入要删除的用户名: ");
    scanf("%s", targetUsername);
    
    char choose;
    printf("确认 (y/n)? : ");
    scanf(" %c", &choose);
    if (choose != 'Y' && choose != 'y') return;
    
    //查找要删除的用户
    int index = -1;
    for (int i = 0; i < user_count; i++) {
        if (strcmp(users[i].username, targetUsername) == 0) {
            index = i;
            break;
        }
    }
    
    if (index == -1) {
        printf("未找到用户 %s。\n", targetUsername);
        return;
    }
    
    //从用户列表中移除该用户
    for (int i = index; i < user_count - 1; i++) {
        users[i] = users[i + 1];
    }
    user_count--;
    
    Save_Users();
    
    //更新房间信息
    for (int i = 0; i < room_count; i++) {
        //移除该用户在房间后续预订列表中的信息
        int j = 0;
        while (j < rooms[i].later_count) {
            if (strcmp(rooms[i].later_bookedBy[j].username, targetUsername) == 0) {
                for (int k = j; k < rooms[i].later_count - 1; k++) {
                    rooms[i].later_bookedBy[k] = rooms[i].later_bookedBy[k + 1];
                }
                rooms[i].later_count--;
                rooms[i].reservedCount--;
            } else {
                j++;
            }
        }
        
        if (strcmp(rooms[i].bookedBy, targetUsername) == 0) {
            strcpy(rooms[i].bookedBy, "None");
            char currentDate[MAX_DATE_LEN];
            GetCurrentDate(currentDate);
            strcpy(rooms[i].startDate, currentDate);
            strcpy(rooms[i].endDate, currentDate);
            rooms[i].reservedCount--;
            
            if (rooms[i].later_count > 0) {
                strcpy(rooms[i].bookedBy, rooms[i].later_bookedBy[0].username);
                strcpy(rooms[i].startDate, rooms[i].later_bookedBy[0].startDate);
                strcpy(rooms[i].endDate, rooms[i].later_bookedBy[0].endDate);
                
                for (int k = 0; k < rooms[i].later_count - 1; k++) {
                    rooms[i].later_bookedBy[k] = rooms[i].later_bookedBy[k + 1];
                }
                rooms[i].later_count--;
            }
        }
    }
    
    Save_Rooms();
    
    //更新请求信息
    Load_Requests();
    int new_count = 0;
    Request temp_requests[MAX_REQUESTS];
    
    for (int i = 0; i < request_count; i++) {
        if (strcmp(requests[i].username, targetUsername) != 0) {
            temp_requests[new_count++] = requests[i];
        }
    }
    
    for (int i = 0; i < new_count; i++) {
        requests[i] = temp_requests[i];
    }
    request_count = new_count;
    
    Save_Requests();
    printf("用户 %s 已成功删除。\n", targetUsername);
}

//修改用户信息
void Modify_User() {
    View_Users();
    
    char targetUsername[MAX_NAME_LEN];
    printf("请输入要修改的用户名: ");
    scanf("%s", targetUsername);
    
    int index = -1;
    for (int i = 0; i < user_count; i++) {
        if (strcmp(users[i].username, targetUsername) == 0) {
            index = i;
            break;
        }
    }
    
    if (index == -1) {
        printf("未找到用户。\n");
        return;
    }
    
    char choice[10];
    while (1) {
        printf("\n您想修改什么信息？\n");
        printf("1. 用户名\n");
        printf("2. 密码\n");
        printf("3. 身份\n");
        printf("4. 余额\n");
        printf("0. 退出修改\n");
        printf("选择 >> ");
        scanf("%s", choice);
        
        if (strcmp(choice, "0") == 0) {
            break;
        } else if (strcmp(choice, "1") == 0) {
            char newUsername[MAX_NAME_LEN];
            printf("请输入新的用户名: ");
            scanf("%s", newUsername);
            
            //检查新用户名是否已存在
            for (int i = 0; i < user_count; i++) {
                if (strcmp(users[i].username, newUsername) == 0) {
                    printf("该用户名已存在。请选择另一个。\n");
                    continue;
                }
            }
            
            char oldUsername[MAX_NAME_LEN];
            strcpy(oldUsername, users[index].username);
            strcpy(users[index].username, newUsername);
            
            //更新房间数据中的用户名
            for (int i = 0; i < room_count; i++) {
                if (strcmp(rooms[i].bookedBy, oldUsername) == 0) {
                    strcpy(rooms[i].bookedBy, newUsername);
                }
                
                for (int j = 0; j < rooms[i].later_count; j++) {
                    if (strcmp(rooms[i].later_bookedBy[j].username, oldUsername) == 0) {
                        strcpy(rooms[i].later_bookedBy[j].username, newUsername);
                    }
                }
            }
            
            Save_Rooms();
            
            //更新请求数据中的用户名
            Load_Requests();
            for (int i = 0; i < request_count; i++) {
                if (strcmp(requests[i].username, oldUsername) == 0) {
                    strcpy(requests[i].username, newUsername);
                }
            }
            
            Save_Requests();
            printf("用户名修改成功。\n");
        } else if (strcmp(choice, "2") == 0) {
            char newPassword[MAX_NAME_LEN];
            printf("请输入新的密码: ");
            scanf("%s", newPassword);
            strcpy(users[index].password, newPassword);
            printf("密码修改成功。\n");
        } else if (strcmp(choice, "3") == 0) {
            char newRole[20];
            printf("请输入新的身份 (Ordinary member, VIP member, Administrator): ");
            scanf("%s", newRole);
            
            if (strcmp(newRole, "Ordinary member") != 0 && 
                strcmp(newRole, "VIP member") != 0 && 
                strcmp(newRole, "Administrator") != 0) {
                printf("无效的身份。请输入有效的身份 (Ordinary member, VIP member, Administrator)。\n");
                continue;
            }
            
            strcpy(users[index].role, newRole);
            printf("身份修改成功。\n");
        } else if (strcmp(choice, "4") == 0) {
            double newBalance;
            printf("请输入新的余额: $");
            scanf("%lf", &newBalance);
            
            if (newBalance < 0) {
                printf("余额不能为负数。请输入有效的余额。\n");
                continue;
            }
            
            users[index].balance = newBalance;
            printf("余额修改成功。\n");
        } else {
            printf("无效的选择。请重试。\n");
        }
    }
    
    Save_Users();
}

//查看请求信息
void View_Requests() {
    Load_Requests();
    
    if (request_count == 0) {
        printf("没有找到请求。\n");
        return;
    }
    
    printf("%-11s %-13s %-10s %-15s\n", "Number", "Username", "Amount", "Request-Date");
    for (int i = 0; i < request_count; i++) {
        printf("%-11d %-13s $%-10.2lf %-15s\n",
               requests[i].requestNumber,
               requests[i].username,
               requests[i].Top_up,
               requests[i].requestDate);
    }
}

//处理订单
void Process_Request() {
    Load_Requests();
    
    if (request_count == 0) {
        printf("没有待处理的请求。\n");
        return;
    }
    
    View_Requests();
    
    char input[50];
    printf("输入要处理的请求号: ");
    scanf("%s", input);
    
    char* endptr;
    int requestNumber = strtol(input, &endptr, 10);
    if (*endptr != '\0' || requestNumber <= 0) {
        printf("无效的请求号。\n");
        return;
    }
    
    int index = -1;
    for (int i = 0; i < request_count; i++) {
        if (requests[i].requestNumber == requestNumber) {
            index = i;
            break;
        }
    }
    
    if (index == -1) {
        printf("请求不存在。\n");
        return;
    }
    
    char choice;
    printf("您要处理这个请求吗 (y/n)? ");
    scanf(" %c", &choice);
    
    if (choice == 'y' || choice == 'Y') {
        //处理请求
        for (int i = 0; i < user_count; i++) {
            if (strcmp(users[i].username, requests[index].username) == 0) {
                users[i].balance += requests[index].Top_up;
                if (requests[index].Top_up >= 1000 && 
                    strcmp(users[i].role, "Administrator") != 0 && 
                    strcmp(users[i].role, "VIP member") != 0) {
                    strcpy(users[i].role, "VIP member");
                }
                break;
            }
        }
        
        Save_Users();
        printf("请求处理成功。\n");
    } else {
        printf("请求被拒绝。\n");
    }
    
    //删除已处理或拒绝的请求
    for (int i = index; i < request_count - 1; i++) {
        requests[i] = requests[i + 1];
    }
    request_count--;
    
    Save_Requests();
}

//系统运行
//初始化数据文件（检测文件丢失或首次启动）
void System_Initialize() {
    //设置文件路径
    if (IsDataRunning) {
        strcpy(UserData, "data/user.txt");
        strcpy(RoomData, "data/room.txt");
        strcpy(RequestData, "data/request.txt");
    } else {
        strcpy(UserData, "../data/user.txt");
        strcpy(RoomData, "../data/room.txt");
        strcpy(RequestData, "../data/request.txt");
    }
    
    //创建data目录（如果不存在）
    system("mkdir data 2>nul");
    
    //检测文件完整性
    FILE* user_data = fopen(UserData, "r");
    if (!user_data) {
        //初始化用户数据文件
        user_data = fopen(UserData, "w");
        if (user_data) {
            fprintf(user_data, "admin|admin|Administrator|999999999\n");
            fclose(user_data);
        } else {
            IsDataRunning = 0;
        }
    } else {
        fclose(user_data);
    }
    
    FILE* room_data = fopen(RoomData, "r");
    if (!room_data) {
        //初始化房间数据文件
        room_data = fopen(RoomData, "w");
        if (room_data) {
            char currentDate[MAX_DATE_LEN];
            GetCurrentDate(currentDate);
            fprintf(room_data, "101|Single|150|0|None|%s|%s\n", currentDate, currentDate);
            fprintf(room_data, "201|Double|250|0|None|%s|%s\n", currentDate, currentDate);
            fprintf(room_data, "301|Suite|1150|0|None|%s|%s\n", currentDate, currentDate);
            fclose(room_data);
        } else {
            IsDataRunning = 0;
        }
    } else {
        fclose(room_data);
    }
    
    FILE* request_data = fopen(RequestData, "r");
    if (!request_data) {
        //初始化请求数据文件
        request_data = fopen(RequestData, "w");
        if (request_data) {
            fclose(request_data);
        } else {
            IsDataRunning = 0;
        }
    } else {
        fclose(request_data);
    }
}

//初始化数据（自动退房）
void System_Initialize_Room() {
    Load_Rooms();
    char currentDate[MAX_DATE_LEN];
    GetCurrentDate(currentDate);
    
    for (int i = 0; i < room_count; i++) {
        if (strcmp(rooms[i].endDate, currentDate) < 0) {
            if (rooms[i].later_count > 0) {
                //如果有后续预订，将后续预订提前
                strcpy(rooms[i].bookedBy, rooms[i].later_bookedBy[0].username);
                strcpy(rooms[i].startDate, rooms[i].later_bookedBy[0].startDate);
                strcpy(rooms[i].endDate, rooms[i].later_bookedBy[0].endDate);
                
                for (int j = 0; j < rooms[i].later_count - 1; j++) {
                    rooms[i].later_bookedBy[j] = rooms[i].later_bookedBy[j + 1];
                }
                rooms[i].later_count--;
                rooms[i].reservedCount--;
            } else {
                //如果没有后续预订，将房间设置为未预订
                strcpy(rooms[i].bookedBy, "None");
                strcpy(rooms[i].startDate, currentDate);
                strcpy(rooms[i].endDate, currentDate);
                rooms[i].reservedCount = 0;
            }
        }
    }
    
    Save_Rooms();
}

//登录
void Login() {
    while (1) {
        char username[MAX_NAME_LEN];
        char password[MAX_NAME_LEN];
        
        printf("用户名 >> ");
        scanf("%s", username);
        printf("密码 >> ");
        scanf("%s", password);
        
        Load_Users();
        
        for (int i = 0; i < user_count; i++) {
            if (strcmp(users[i].username, username) == 0 && 
                strcmp(users[i].password, password) == 0) {
                strcpy(Now_User, username);
                IsUserLogin = 1;
                return;
            }
        }
        
        printf("用户名或密码无效。\n");
        printf("重试还是退出？\n");
        
        for (int j = 0; j < 42; j++) {
            if (j == 8) printf("1.重试");
            else printf(" ");
        }
        printf("\n");
        
        for (int j = 0; j < 39; j++) {
            if (j == 8) printf("2.退出");
            else printf(" ");
        }
        printf("\n");
        
        char n;
        printf("选择 >> ");
        scanf(" %c", &n);
        
        if (n == '1') {
            continue;
        } else if (n == '2') {
            return;
        } else {
            printf("请重试！\n");
        }
    }
}

//注册
void Register() {
    while (1) {
        char username[MAX_NAME_LEN];
        char password[MAX_NAME_LEN];
        
        printf("用户名 >> ");
        scanf("%s", username);
        printf("密码 >> ");
        scanf("%s", password);
        
        Load_Users();
        
        int UserNameExist = 0;
        for (int i = 0; i < user_count; i++) {
            if (strcmp(users[i].username, username) == 0) {
                printf("用户名已存在。\n");
                printf("重试还是退出？\n");
                UserNameExist = 1;
                
                for (int j = 0; j < 42; j++) {
                    if (j == 8) printf("1.重试");
                    else printf(" ");
                }
                printf("\n");
                
                for (int j = 0; j < 39; j++) {
                    if (j == 8) printf("2.退出");
                    else printf(" ");
                }
                printf("\n");
                
                char n;
                printf("选择 >> ");
                scanf(" %c", &n);
                
                if (n == '1') {
                    break;
                } else if (n == '2') {
                    return;
                } else {
                    printf("请重试！\n");
                    break;
                }
            }
        }
        
        if (!UserNameExist) {
            User NewUser;
            strcpy(NewUser.username, username);
            strcpy(NewUser.password, password);
            strcpy(NewUser.role, "Ordinary member");
            NewUser.balance = 0.0;
            
            if (user_count < MAX_USERS) {
                users[user_count] = NewUser;
                user_count++;
            }
            
            Save_Users();
            printf("注册成功。\n");
            printf("请登录。\n");
            Login();
            return;
        }
    }
}

//副菜单功能
void Side_Menu(int order) {
    if (order == 1) {
        while (1) {
            clear_screen();
            
            for (int i = 0; i < 55; i++) {
                if (i == 28) printf("酒店管理系统");
                else printf("_");
            }
            printf("\n");
            
            printf("欢迎, %s! (%s)\n", Now_User, View_Role());
            View_Balance();
            
            double discount = View_Discount(View_Role());
            printf("您可以享受的折扣是 %.0lf%%\n", (1.0 - discount) * 100);
            printf("\n");
            
            for (int i = 0; i < 48; i++) {
                if (i == 28) printf("1.按日期查找");
                else printf(" ");
            }
            printf("\n");
            
            for (int i = 0; i < 48; i++) {
                if (i == 28) printf("2.按类型查找");
                else printf(" ");
            }
            printf("\n");
            
            for (int i = 0; i < 48; i++) {
                if (i == 28) printf("3.按价格查找");
                else printf(" ");
            }
            printf("\n\n");
            
            char currentDate[MAX_DATE_LEN];
            GetCurrentDate(currentDate);
            for (int j = 0; j < 65; j++) {
                if (j == 57) printf("%s", currentDate);
                else printf(" ");
            }
            printf("\n");
            
            for (int i = 0; i < 55; i++) {
                if (i == 27) printf("欢迎来到酒店");
                else printf("_");
            }
            printf("\n");
            
            printf("您要查找可用房间吗 (y/n)? : ");
            char choose;
            scanf(" %c", &choose);
            
            if (choose == 'Y' || choose == 'y') {
                char n[10];
                printf("选择 >> ");
                scanf("%s", n);
                
                if (strcmp(n, "1") == 0 || strcmp(n, "2") == 0 || strcmp(n, "3") == 0) {
                    Find_Rooms(atoi(n));
                } else {
                    printf("无效的选择。\n");
                }
                
                printf("您要退出吗 (y/n)? : ");
                scanf(" %c", &choose);
                if (choose == 'Y' || choose == 'y') {
                    break;
                }
            } else if (choose == 'N' || choose == 'n') {
                break;
            } else {
                printf("您要退出吗 (y/n)? : ");
                scanf(" %c", &choose);
                if (choose == 'Y' || choose == 'y') {
                    break;
                }
            }
        }
    } else if (order == 2) {
        while (1) {
            clear_screen();
            
            for (int i = 0; i < 55; i++) {
                if (i == 28) printf("酒店管理系统");
                else printf("_");
            }
            printf("\n");
            
            printf("欢迎, %s! (%s)\n", Now_User, View_Role());
            View_Balance();
            
            double discount = View_Discount(View_Role());
            printf("您可以享受的折扣是 %.0lf%%\n", (1.0 - discount) * 100);
            printf("\n");
            
            for (int j = 0; j < 39; j++) {
                if (j == 30) printf("房间列表");
                else printf(" ");
            }
            printf("\n");
            
            View_Rooms();
            printf("\n");
            
            char currentDate[MAX_DATE_LEN];
            GetCurrentDate(currentDate);
            for (int j = 0; j < 65; j++) {
                if (j == 57) printf("%s", currentDate);
                else printf(" ");
            }
            printf("\n");
            
            for (int i = 0; i < 55; i++) {
                if (i == 27) printf("欢迎来到酒店");
                else printf("_");
            }
            printf("\n");
            
            printf("您要预订房间吗 (y/n)? : ");
            char choose;
            scanf(" %c", &choose);
            
            if (choose == 'Y' || choose == 'y') {
                char n[10];
                printf("请输入房间号 : ");
                scanf("%s", n);
                Book_Room(n);
                
                if (IsTradeCompleted) {
                    printf("预订成功！\n");
                    IsTradeCompleted = 0;
                } else {
                    printf("预订取消。\n");
                }
                
                printf("您要退出吗 (y/n)? : ");
                scanf(" %c", &choose);
                if (choose == 'Y' || choose == 'y') {
                    break;
                }
            } else if (choose == 'N' || choose == 'n') {
                break;
            } else {
                printf("您要退出吗 (y/n)? : ");
                scanf(" %c", &choose);
                if (choose == 'Y' || choose == 'y') {
                    break;
                }
            }
        }
    } else if (order == 3) {
        while (1) {
            clear_screen();
            
            for (int i = 0; i < 55; i++) {
                if (i == 28) printf("酒店管理系统");
                else printf("_");
            }
            printf("\n");
            
            printf("欢迎, %s! (%s)\n", Now_User, View_Role());
            View_Balance();
            
            double discount = View_Discount(View_Role());
            printf("您可以享受的折扣是 %.0lf%%\n", (1.0 - discount) * 100);
            printf("\n");
            
            for (int j = 0; j < 39; j++) {
                if (j == 29) printf("我的房间");
                else printf(" ");
            }
            printf("\n");
            
            View_Booked_Rooms();
            printf("\n");
            
            char currentDate[MAX_DATE_LEN];
            GetCurrentDate(currentDate);
            for (int j = 0; j < 65; j++) {
                if (j == 57) printf("%s", currentDate);
                else printf(" ");
            }
            printf("\n");
            
            for (int i = 0; i < 55; i++) {
                if (i == 27) printf("欢迎来到酒店");
                else printf("_");
            }
            printf("\n");
            
            printf("您要取消预订吗 (y/n)? : ");
            char choose;
            scanf(" %c", &choose);
            
            if (choose == 'Y' || choose == 'y') {
                char n[10];
                printf("请输入房间号 : ");
                scanf("%s", n);
                Cancel_Booking(n);
                
                if (IsTradeCompleted) {
                    IsTradeCompleted = 0;
                } else {
                    printf("取消操作取消。\n");
                }
                
                printf("您要退出吗 (y/n)? : ");
                scanf(" %c", &choose);
                if (choose == 'Y' || choose == 'y') {
                    break;
                }
            } else if (choose == 'N' || choose == 'n') {
                break;
            } else {
                printf("您要退出吗 (y/n)? : ");
                scanf(" %c", &choose);
                if (choose == 'Y' || choose == 'y') {
                    break;
                }
            }
        }
    } else if (order == 4) {
        while (1) {
            clear_screen();
            
            for (int i = 0; i < 55; i++) {
                if (i == 28) printf("酒店管理系统");
                else printf("_");
            }
            printf("\n");
            
            printf("欢迎, %s! (%s)\n", Now_User, View_Role());
            View_Balance();
            
            double discount = View_Discount(View_Role());
            printf("您可以享受的折扣是 %.0lf%%\n", (1.0 - discount) * 100);
            printf("\n");
            
            for (int j = 0; j < 39; j++) {
                if (j == 29) printf("我的房间");
                else printf(" ");
            }
            printf("\n");
            
            View_Booked_Rooms();
            printf("\n");
            
            char currentDate[MAX_DATE_LEN];
            GetCurrentDate(currentDate);
            for (int j = 0; j < 65; j++) {
                if (j == 57) printf("%s", currentDate);
                else printf(" ");
            }
            printf("\n");
            
            for (int i = 0; i < 55; i++) {
                if (i == 27) printf("欢迎来到酒店");
                else printf("_");
            }
            printf("\n");
            
            printf("您要退出吗 (y/n)? : ");
            char choose;
            scanf(" %c", &choose);
            if (choose == 'Y' || choose == 'y') {
                break;
            }
        }
    } else if (order == 5) {
        while (1) {
            clear_screen();
            
            for (int i = 0; i < 55; i++) {
                if (i == 28) printf("酒店管理系统");
                else printf("_");
            }
            printf("\n");
            
            printf("欢迎, %s! (%s)\n", Now_User, View_Role());
            View_Balance();
            
            double discount = View_Discount(View_Role());
            printf("您可以享受的折扣是 %.0lf%%\n", (1.0 - discount) * 100);
            printf("\n");
            
            for (int j = 0; j < 39; j++) {
                if (j == 28) printf("充值规则");
                else printf(" ");
            }
            printf("\n");
            
            for (int j = 0; j < 70; j++) {
                if (j > 7 && j < 64) printf("~");
                else printf(" ");
            }
            printf("\n");
            
            for (int j = 0; j < 70; j++) {
                if (j == 8) printf("欢迎！");
                else printf(" ");
            }
            printf("\n");
            
            for (int j = 0; j < 70; j++) {
                if (j == 8) printf("当您提交充值金额时，");
                else printf(" ");
            }
            printf("\n");
            
            for (int j = 0; j < 18; j++) {
                if (j == 8) printf("我们会将订单转交给管理员系统。");
                else printf(" ");
            }
            printf("\n");
            
            for (int j = 0; j < 70; j++) {
                if (j == 8) printf("所以充值后请联系您的管理员。");
                else printf(" ");
            }
            printf("\n");
            
            for (int j = 0; j < 18; j++) {
                if (j == 8) printf("如果单次充值金额大于1000，");
                else printf(" ");
            }
            printf("\n");
            
            for (int j = 0; j < 18; j++) {
                if (j == 8) printf("您可以选择成为VIP，这不额外收费！");
                else printf(" ");
            }
            printf("\n");
            
            for (int j = 0; j < 70; j++) {
                if (j > 7 && j < 64) printf("~");
                else printf(" ");
            }
            printf("\n\n");
            
            char currentDate[MAX_DATE_LEN];
            GetCurrentDate(currentDate);
            for (int j = 0; j < 65; j++) {
                if (j == 57) printf("%s", currentDate);
                else printf(" ");
            }
            printf("\n");
            
            for (int i = 0; i < 55; i++) {
                if (i == 27) printf("欢迎来到酒店");
                else printf("_");
            }
            printf("\n");
            
            Recharge_Balance();
            if (IsTradeCompleted) {
                printf("充值申请发送成功！\n");
                IsTradeCompleted = 0;
            } else {
                printf("申请已取消。\n");
            }
            
            printf("您要退出吗 (y/n)? : ");
            char choose;
            scanf(" %c", &choose);
            if (choose == 'Y' || choose == 'y') {
                break;
            }
        }
    } else if (order == 6) {
        while (1) {
            clear_screen();
            
            for (int i = 0; i < 33; i++) {
                if (i == 16) printf("酒店管理系统");
                else printf("_");
            }
            printf("\n");
            
            printf("欢迎, %s! (%s)\n", Now_User, View_Role());
            View_Balance();
            
            double discount = View_Discount(View_Role());
            printf("您可以享受的折扣是 %.0lf%%\n", (1.0 - discount) * 100);
            printf("\n");
            
            for (int j = 0; j < 39; j++) {
                if (j == 15) printf("1.更改用户名");
                else printf(" ");
            }
            printf("\n");
            
            for (int j = 0; j < 40; j++) {
                if (j == 15) printf("2.更改密码");
                else printf(" ");
            }
            printf("\n");
            
            for (int j = 0; j < 40; j++) {
                if (j == 15) printf("3.删除账户");
                else printf(" ");
            }
            printf("\n");
            
            for (int j = 0; j < 40; j++) {
                if (j == 15) printf("0.退出");
                else printf(" ");
            }
            printf("\n");
            
            char currentDate[MAX_DATE_LEN];
            GetCurrentDate(currentDate);
            for (int j = 0; j < 40; j++) {
                if (j == 36) printf("%s", currentDate);
                else printf(" ");
            }
            printf("\n");
            
            for (int i = 0; i < 33; i++) {
                if (i == 16) printf("欢迎来到酒店");
                else printf("_");
            }
            printf("\n");
            
            char n;
            printf("选择 >> ");
            scanf(" %c", &n);
            
            char rename[MAX_NAME_LEN];
            char repassword[MAX_NAME_LEN];
            char accepted[10];
            
            switch (n) {
                case '0':
                    return;
                case '1':
                    printf("请输入'yes'继续 : ");
                    scanf("%s", accepted);
                    if (strcmp(accepted, "yes") != 0) break;
                    
                    printf("请输入要更改的用户名 : ");
                    scanf("%s", rename);
                    Change_Username(rename);
                    break;
                case '2':
                    printf("请输入'yes'继续 : ");
                    scanf("%s", accepted);
                    if (strcmp(accepted, "yes") != 0) break;
                    
                    printf("请输入要更改的密码 : ");
                    scanf("%s", repassword);
                    Change_Password(repassword);
                    break;
                case '3':
                    system("color 4");
                    printf("这将删除您的所有个人数据！\n");
                    printf("请输入'yes'继续 : ");
                    scanf("%s", accepted);
                    if (strcmp(accepted, "yes") != 0) break;
                    
                    printf("确认？\n");
                    printf("请输入'yes'继续 : ");
                    scanf("%s", accepted);
                    if (strcmp(accepted, "yes") != 0) break;
                    
                    Delete_Account();
                    system("color 6");
                    printf("感谢您的陪伴！\n");
                    printf("愿您有一天能与您的重要之人重逢！\n");
                    system("pause");
                    break;
                default:
                    break;
            }
            
            char choose;
            printf("您要退出吗 (y/n)? : ");
            scanf(" %c", &choose);
            
            if (IsUserLogin && (choose == 'Y' || choose == 'y')) {
                system("color 07");
                break;
            } else if (!IsUserLogin && (choose == 'Y' || choose == 'y')) {
                system("color 07");
                break;
            } else if (!IsUserLogin && (choose == 'N' || choose == 'n')) {
                printf("您已更改某些内容，应退出。\n");
                system("pause");
                system("color 07");
                break;
            } else {
                system("color 07");
            }
        }
    } else if (order == 7) {
        while (1) {
            clear_screen();
            
            for (int i = 0; i < 33; i++) {
                if (i == 16) printf("酒店管理系统");
                else printf("_");
            }
            printf("\n");
            
            printf("欢迎, %s! (%s)\n", Now_User, View_Role());
            printf("\n");
            
            for (int j = 0; j < 39; j++) {
                if (j == 17) printf("1.添加房间");
                else printf(" ");
            }
            printf("\n");
            
            for (int j = 0; j < 39; j++) {
                if (j == 17) printf("2.删除房间");
                else printf(" ");
            }
            printf("\n");
            
            for (int j = 0; j < 39; j++) {
                if (j == 17) printf("3.修改房间");
                else printf(" ");
            }
            printf("\n");
            
            for (int j = 0; j < 39; j++) {
                if (j == 17) printf("4.添加用户");
                else printf(" ");
            }
            printf("\n");
            
            for (int j = 0; j < 39; j++) {
                if (j == 17) printf("5.删除用户");
                else printf(" ");
            }
            printf("\n");
            
            for (int j = 0; j < 39; j++) {
                if (j == 17) printf("6.修改用户");
                else printf(" ");
            }
            printf("\n");
            
            for (int j = 0; j < 39; j++) {
                if (j == 17) printf("7.处理请求");
                else printf(" ");
            }
            printf("\n");
            
            for (int j = 0; j < 40; j++) {
                if (j == 17) printf("0.退出");
                else printf(" ");
            }
            printf("\n");
            
            char currentDate[MAX_DATE_LEN];
            GetCurrentDate(currentDate);
            for (int j = 0; j < 40; j++) {
                if (j == 36) printf("%s", currentDate);
                else printf(" ");
            }
            printf("\n");
            
            for (int i = 0; i < 33; i++) {
                if (i == 16) printf("欢迎来到酒店");
                else printf("_");
            }
            printf("\n");
            
            char n;
            printf("选择 >> ");
            scanf(" %c", &n);
            
            switch (n) {
                case '0':
                    return;
                case '1':
                    Add_Room();
                    break;
                case '2':
                    Delete_Room();
                    break;
                case '3':
                    Modify_Room();
                    break;
                case '4':
                    Add_User();
                    break;
                case '5':
                    Delete_User();
                    break;
                case '6':
                    Modify_User();
                    break;
                case '7':
                    View_Requests();
                    Process_Request();
                    break;
                default:
                    break;
            }
            
            printf("您要退出吗 (y/n)? : ");
            char choose;
            scanf(" %c", &choose);
            if (choose == 'Y' || choose == 'y') {
                break;
            }
        }
    }
}

//主菜单功能
void Main_Menu() {
    clear_screen();
    
    for (int i = 0; i < 33; i++) {
        if (i == 16) printf("酒店管理系统");
        else printf("_");
    }
    printf("\n");
    
    printf("欢迎, %s! (%s)\n", Now_User, View_Role());
    View_Balance();
    
    double discount = View_Discount(View_Role());
    printf("您可以享受的折扣是 %.0lf%%\n", (1.0 - discount) * 100);
    printf("\n");
    
    for (int j = 0; j < 39; j++) {
        if (j == 18) printf("1.可用房间");
        else printf(" ");
    }
    printf("\n");
    
    for (int j = 0; j < 39; j++) {
        if (j == 18) printf("2.入住");
        else printf(" ");
    }
    printf("\n");
    
    for (int j = 0; j < 38; j++) {
        if (j == 18) printf("3.退房");
        else printf(" ");
    }
    printf("\n");
    
    for (int j = 0; j < 40; j++) {
        if (j == 18) printf("4.我的房间");
        else printf(" ");
    }
    printf("\n");
    
    for (int j = 0; j < 39; j++) {
        if (j == 18) printf("5.充值");
        else printf(" ");
    }
    printf("\n");
    
    for (int j = 0; j < 40; j++) {
        if (j == 18) printf("6.设置");
        else printf(" ");
    }
    printf("\n");
    
    if (strcmp(View_Role(), "Administrator") == 0) {
        for (int j = 0; j < 33; j++) {
            if (j == 18) printf("7.管理");
            else printf(" ");
        }
        printf("\n");
    }
    
    for (int j = 0; j < 40; j++) {
        if (j == 18) printf("0.登出");
        else printf(" ");
    }
    printf("\n\n");
    
    char currentDate[MAX_DATE_LEN];
    GetCurrentDate(currentDate);
    for (int j = 0; j < 40; j++) {
        if (j == 36) printf("%s", currentDate);
        else printf(" ");
    }
    printf("\n");
    
    for (int i = 0; i < 33; i++) {
        if (i == 16) printf("欢迎来到酒店");
        else printf("_");
    }
    printf("\n");
    
    char n;
    printf("选择 >> ");
    scanf(" %c", &n);
    
    switch (n) {
        case '0':
            IsUserLogin = 0;
            break;
        case '1':
            Side_Menu(1);
            if (!IsUserLogin) break;
            Main_Menu();
            break;
        case '2':
            Side_Menu(2);
            if (!IsUserLogin) break;
            Main_Menu();
            break;
        case '3':
            Side_Menu(3);
            if (!IsUserLogin) break;
            Main_Menu();
            break;
        case '4':
            Side_Menu(4);
            if (!IsUserLogin) break;
            Main_Menu();
            break;
        case '5':
            Side_Menu(5);
            if (!IsUserLogin) break;
            Main_Menu();
            break;
        case '6':
            Side_Menu(6);
            if (!IsUserLogin) break;
            if (IsUserLogin) Main_Menu();
            break;
        case '7':
            if (strcmp(View_Role(), "Administrator") == 0) {
                Side_Menu(7);
                if (!IsUserLogin) break;
                Main_Menu();
            } else {
                Main_Menu();
                if (!IsUserLogin) break;
            }
            break;
        default:
            Main_Menu();
            break;
    }
}

//登录菜单功能
void Login_Menu() {
    clear_screen();
    
    for (int i = 0; i < 33; i++) {
        if (i == 16) printf("酒店管理系统");
        else printf("_");
    }
    printf("\n\n");
    
    for (int j = 0; j < 42; j++) {
        if (j == 19) printf("1.登录");
        else printf(" ");
    }
    printf("\n");
    
    for (int j = 0; j < 39; j++) {
        if (j == 19) printf("2.注册");
        else printf(" ");
    }
    printf("\n");
    
    for (int j = 0; j < 43; j++) {
        if (j == 19) printf("0.退出");
        else printf(" ");
    }
    printf("\n");
    
    char currentDate[MAX_DATE_LEN];
    GetCurrentDate(currentDate);
    for (int j = 0; j < 40; j++) {
        if (j == 36) printf("%s", currentDate);
        else printf(" ");
    }
    printf("\n");
    
    for (int i = 0; i < 33; i++) {
        if (i == 16) printf("欢迎来到酒店");
        else printf("_");
    }
    printf("\n");
    
    char n;
    printf("选择 >> ");
    scanf(" %c", &n);
    
    switch (n) {
        case '1':
            Login();
            if (!IsUserLogin) {
                Login_Menu();
            } else {
                Main_Menu();
                Login_Menu();
            }
            break;
        case '2':
            Register();
            if (!IsUserLogin) {
                Login_Menu();
            } else {
                Main_Menu();
                Login_Menu();
            }
            break;
        case '0':
            break;
        default:
            Login_Menu();
    }
}

//主函数
int main() {
    system("color 07");
    System_Initialize();
    if (!IsDataRunning) System_Initialize();
    System_Initialize_Room();
    Login_Menu();
    return 0;
}
