#ifndef PARKING_H
#define PARKING_H
#define ZONE_COUNT 3
#define SLOTS_PER_ZONE 20
#define MAX_SLOTS (ZONE_COUNT * SLOTS_PER_ZONE)
#define PARKING_RATE_PER_HOUR 30.0
#define REG_LEN 20
#define OWNER_LEN 60
#define TYPE_LEN 16
#define ZONE_LEN 4

typedef struct Vehicle {
    int id;
    char reg[REG_LEN], owner[OWNER_LEN], type[TYPE_LEN], zone[ZONE_LEN], slot[8], tracking_id[25];
    long entry_time;
    struct Vehicle *next;
} Vehicle;

typedef struct BSTNode {
    char key[REG_LEN];
    Vehicle *vehicle;
    struct BSTNode *left, *right;
} BSTNode;

typedef struct WaitNode { char reg[REG_LEN], owner[OWNER_LEN], type[TYPE_LEN]; int priority; long requested_at; struct WaitNode *next; } WaitNode;
typedef struct ActivityNode { char message[160]; long at; struct ActivityNode *next; } ActivityNode;
typedef struct BTreeNode {
    int n, leaf;
    int keys[3];
    struct BTreeNode *child[4];
} BTreeNode;

extern Vehicle *vehicle_head;
extern BSTNode *vehicle_root;
extern BTreeNode *id_index;
extern int next_id;
extern WaitNode *wait_head, *wait_tail;
extern ActivityNode *activity_top;

void load_data(void);
int park_vehicle(const char*,const char*,const char*,const char*,char*,char*,int*,char*);
int exit_vehicle(const char*,double*);
Vehicle *find_vehicle(const char*);
Vehicle *find_vehicle_by_tracking(const char*);
int active_count(void);
void print_vehicles_json(char*, unsigned long);
void print_slots_json(char*, unsigned long);
void bst_insert(Vehicle*);
void bst_delete(const char*);
void btree_insert(int);
int btree_search(int);
void btree_delete(int);
Vehicle *find_vehicle_by_id_binary(int);
int binary_search_ids(int*,int,int);
int add_waitlist(const char*,const char*,const char*,int);
int promote_waitlist(char*,char*,char*,char*,char*,int*,char*);
void print_waitlist_json(char*, unsigned long);
void print_activity_json(char*, unsigned long);
void print_dsa_json(char*, unsigned long);
void build_route_json(const char*,const char*,char*,unsigned long);
#endif
