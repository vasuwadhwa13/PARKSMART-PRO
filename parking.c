#include "parking.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

Vehicle *vehicle_head=NULL;
BSTNode *vehicle_root=NULL;
BTreeNode *id_index=NULL;
int next_id=1;
WaitNode *wait_head=NULL, *wait_tail=NULL;
ActivityNode *activity_top=NULL;
static int slot_used[ZONE_COUNT][SLOTS_PER_ZONE];
static unsigned long total_parked=0, total_exited=0;
static unsigned long tracking_counter=0;

static void copystr(char *d,const char*s,size_t n){snprintf(d,n,"%s",s?s:"");}
static int zone_index(const char *z){if(!z)return -1;if(!strcmp(z,"A"))return 0;if(!strcmp(z,"B"))return 1;if(!strcmp(z,"C"))return 2;return -1;}
static BSTNode *new_bst(Vehicle*v){BSTNode*n=calloc(1,sizeof(*n));if(n){copystr(n->key,v->reg,sizeof n->key);n->vehicle=v;}return n;}
void bst_insert(Vehicle*v){
    BSTNode **p=&vehicle_root;
    while(*p){int c=strcmp(v->reg,(*p)->key);if(!c)return;p=c<0?&(*p)->left:&(*p)->right;}
    *p=new_bst(v);
}
Vehicle *find_vehicle(const char*key){
    BSTNode*n=vehicle_root;
    while(n){int c=strcmp(key,n->key);if(!c)return n->vehicle;n=c<0?n->left:n->right;}
    return NULL;
}
static BSTNode *min_node(BSTNode*n){while(n&&n->left)n=n->left;return n;}
static BSTNode *del_node(BSTNode*n,const char*k){
    if(!n)return NULL;
    int c=strcmp(k,n->key);
    if(c<0)n->left=del_node(n->left,k);else if(c>0)n->right=del_node(n->right,k);
    else {if(!n->left){BSTNode*t=n->right;free(n);return t;}if(!n->right){BSTNode*t=n->left;free(n);return t;}
        BSTNode*s=min_node(n->right);copystr(n->key,s->key,sizeof n->key);n->vehicle=s->vehicle;n->right=del_node(n->right,s->key);}
    return n;
}
void bst_delete(const char*k){vehicle_root=del_node(vehicle_root,k);}

static BTreeNode *bt_new(int leaf){BTreeNode*n=calloc(1,sizeof(*n));if(n)n->leaf=leaf;return n;}
static void bt_split(BTreeNode*p,int i,BTreeNode*y){
    BTreeNode*z=bt_new(y->leaf);if(!z)return;z->n=1;z->keys[0]=y->keys[2];
    if(!y->leaf){z->child[0]=y->child[2];z->child[1]=y->child[3];}
    y->n=1;
    for(int j=p->n;j>=i+1;j--)p->child[j+1]=p->child[j];
    p->child[i+1]=z;
    for(int j=p->n-1;j>=i;j--)p->keys[j+1]=p->keys[j];
    p->keys[i]=y->keys[1];p->n++;
}
static void bt_nonfull(BTreeNode*n,int k){
    int i=n->n-1;
    if(n->leaf){while(i>=0&&k<n->keys[i]){n->keys[i+1]=n->keys[i];i--;}if(i>=0&&n->keys[i]==k)return;n->keys[i+1]=k;n->n++;}
    else {while(i>=0&&k<n->keys[i])i--;i++;if(n->child[i]->n==3){bt_split(n,i,n->child[i]);if(k>n->keys[i])i++;}bt_nonfull(n->child[i],k);}
}
void btree_insert(int k){
    if(btree_search(k))return;
    if(!id_index){id_index=bt_new(1);if(id_index){id_index->keys[0]=k;id_index->n=1;}return;}
    if(id_index->n==3){BTreeNode*r=bt_new(0);if(!r)return;r->child[0]=id_index;bt_split(r,0,id_index);int i=k>r->keys[0]?1:0;bt_nonfull(r->child[i],k);id_index=r;}
    else bt_nonfull(id_index,k);
}
int btree_search(int k){BTreeNode*n=id_index;while(n){int i=0;while(i<n->n&&k>n->keys[i])i++;if(i<n->n&&k==n->keys[i])return 1;if(n->leaf)return 0;n=n->child[i];}return 0;}
static int bt_pred(BTreeNode*n){while(!n->leaf)n=n->child[n->n];return n->keys[n->n-1];}
static int bt_succ(BTreeNode*n){while(!n->leaf)n=n->child[0];return n->keys[0];}
static void bt_merge(BTreeNode*n,int idx){
    BTreeNode*c=n->child[idx],*s=n->child[idx+1];
    c->keys[1]=n->keys[idx];c->keys[2]=s->keys[0];
    if(!c->leaf){c->child[2]=s->child[0];c->child[3]=s->child[1];}
    c->n=3;
    for(int i=idx+1;i<n->n;i++)n->keys[i-1]=n->keys[i];
    for(int i=idx+2;i<=n->n;i++)n->child[i-1]=n->child[i];
    n->n--;free(s);
}
static void bt_borrow_prev(BTreeNode*n,int idx){
    BTreeNode*c=n->child[idx],*s=n->child[idx-1];
    for(int i=c->n-1;i>=0;i--)c->keys[i+1]=c->keys[i];
    if(!c->leaf)for(int i=c->n;i>=0;i--)c->child[i+1]=c->child[i];
    c->keys[0]=n->keys[idx-1];
    if(!c->leaf)c->child[0]=s->child[s->n];
    n->keys[idx-1]=s->keys[s->n-1];c->n++;s->n--;
}
static void bt_borrow_next(BTreeNode*n,int idx){
    BTreeNode*c=n->child[idx],*s=n->child[idx+1];
    c->keys[c->n]=n->keys[idx];
    if(!c->leaf)c->child[c->n+1]=s->child[0];
    n->keys[idx]=s->keys[0];
    for(int i=1;i<s->n;i++)s->keys[i-1]=s->keys[i];
    if(!s->leaf)for(int i=1;i<=s->n;i++)s->child[i-1]=s->child[i];
    c->n++;s->n--;
}
static void bt_delete_node(BTreeNode*n,int k){
    int idx=0;while(idx<n->n&&n->keys[idx]<k)idx++;
    if(idx<n->n&&n->keys[idx]==k){
        if(n->leaf){for(int i=idx+1;i<n->n;i++)n->keys[i-1]=n->keys[i];n->n--;return;}
        if(n->child[idx]->n>=2){int pred=bt_pred(n->child[idx]);n->keys[idx]=pred;bt_delete_node(n->child[idx],pred);}
        else if(n->child[idx+1]->n>=2){int succ=bt_succ(n->child[idx+1]);n->keys[idx]=succ;bt_delete_node(n->child[idx+1],succ);}
        else {bt_merge(n,idx);bt_delete_node(n->child[idx],k);}return;
    }
    if(n->leaf)return;
    int last=(idx==n->n);
    if(n->child[idx]->n==1){
        if(idx>0&&n->child[idx-1]->n>=2)bt_borrow_prev(n,idx);
        else if(idx<n->n&&n->child[idx+1]->n>=2)bt_borrow_next(n,idx);
        else {if(idx<n->n)bt_merge(n,idx);else{bt_merge(n,idx-1);idx--;}}
    }
    if(last&&idx>n->n)bt_delete_node(n->child[idx-1],k);else bt_delete_node(n->child[idx],k);
}
void btree_delete(int k){
    if(!id_index)return;
    bt_delete_node(id_index,k);
    if(id_index->n==0){BTreeNode*old=id_index;id_index=id_index->leaf?NULL:id_index->child[0];free(old);}
}
static void merge_ids(int*a,int*tmp,int left,int mid,int right){
    int i=left,j=mid+1,k=left;
    while(i<=mid&&j<=right)tmp[k++]=(a[i]<=a[j])?a[i++]:a[j++];
    while(i<=mid)tmp[k++]=a[i++];
    while(j<=right)tmp[k++]=a[j++];
    for(i=left;i<=right;i++)a[i]=tmp[i];
}
static void merge_sort_ids(int*a,int*tmp,int left,int right){
    if(left>=right)return;
    int mid=left+(right-left)/2;
    merge_sort_ids(a,tmp,left,mid);merge_sort_ids(a,tmp,mid+1,right);merge_ids(a,tmp,left,mid,right);
}
Vehicle *find_vehicle_by_id_binary(int id){
    int n=active_count();if(n<=0)return NULL;
    int *ids=malloc((size_t)n*sizeof(int)),*tmp=malloc((size_t)n*sizeof(int));
    if(!ids||!tmp){free(ids);free(tmp);return NULL;}int i=0;
    for(Vehicle*v=vehicle_head;v;v=v->next)ids[i++]=v->id;
    merge_sort_ids(ids,tmp,0,n-1);
    int pos=binary_search_ids(ids,n,id);free(ids);free(tmp);
    if(pos<0||!btree_search(id))return NULL;
    for(Vehicle*v=vehicle_head;v;v=v->next)if(v->id==id)return v;
    return NULL;
}
/* Binary search helper for a sorted integer ID array. */
int binary_search_ids(int*a,int n,int target){int l=0,r=n-1;while(l<=r){int m=l+(r-l)/2;if(a[m]==target)return m;if(a[m]<target)l=m+1;else r=m-1;}return -1;}

static void log_activity(const char *msg){
    ActivityNode*n=calloc(1,sizeof(*n)); if(!n)return;
    copystr(n->message,msg,sizeof n->message); n->at=(long)time(NULL);
    n->next=activity_top; activity_top=n;
    /* Keep the activity stack bounded. */
    ActivityNode*p=activity_top; for(int i=1;p&&p->next&&i<49;i++)p=p->next;
    if(p&&p->next){ActivityNode*q=p->next;p->next=NULL;while(q){ActivityNode*t=q->next;free(q);q=t;}}
}
static void append_file(Vehicle*v){
    FILE*f=fopen("../data/vehicles.txt","a");if(!f)return;
    fprintf(f,"%d|%s|%s|%s|%s|%s|%ld|%s\n",v->id,v->reg,v->owner,v->type,v->zone,v->slot,v->entry_time,v->tracking_id);fclose(f);
}
void load_data(void){
    FILE*f=fopen("../data/vehicles.txt","r");if(!f)return;
    char line[256];
    while(fgets(line,sizeof line,f)){
        Vehicle*v=calloc(1,sizeof(*v));if(!v)break;
        int fields=sscanf(line,"%d|%19[^|]|%59[^|]|%15[^|]|%3[^|]|%7[^|]|%ld|%24[^|\r\n]",&v->id,v->reg,v->owner,v->type,v->zone,v->slot,&v->entry_time,v->tracking_id); if(fields<7){free(v);continue;} if(fields<8||!v->tracking_id[0])snprintf(v->tracking_id,sizeof v->tracking_id,"PS-%06d-%08lX",v->id,(unsigned long)(v->entry_time^(v->id*2654435761u)));
        int zi=zone_index(v->zone);int sn=atoi(strchr(v->slot,'-')?strchr(v->slot,'-')+1:v->slot);
        if(zi<0||sn<1||sn>SLOTS_PER_ZONE||slot_used[zi][sn-1]||find_vehicle(v->reg)){free(v);continue;}
        slot_used[zi][sn-1]=1;v->next=vehicle_head;vehicle_head=v;bst_insert(v);btree_insert(v->id);total_parked++;if(v->id>=next_id)next_id=v->id+1;
    }fclose(f);
}
Vehicle *find_vehicle_by_tracking(const char *tracking){if(!tracking||!*tracking)return NULL;for(Vehicle*v=vehicle_head;v;v=v->next)if(strcmp(v->tracking_id,tracking)==0)return v;return NULL;}
int active_count(void){int n=0;for(Vehicle*v=vehicle_head;v;v=v->next)n++;return n;}
int park_vehicle(const char*reg,const char*owner,const char*type,const char*zone,char*slot,char*err,int*id,char*tracking){
    if(!reg||!*reg||!owner||!*owner){copystr(err,"Registration and owner are required.",160);return 0;}
    int zi=zone_index(zone);if(zi<0){copystr(err,"Choose a valid parking zone (A, B or C).",160);return 0;}
    if(find_vehicle(reg)){copystr(err,"This vehicle is already parked.",160);return 0;}
    int sn=-1;for(int i=0;i<SLOTS_PER_ZONE;i++)if(!slot_used[zi][i]){sn=i;break;}
    if(sn<0){copystr(err,"Selected zone is full. Choose another zone or join the waiting queue.",160);return 0;}
    Vehicle*v=calloc(1,sizeof(*v));if(!v){copystr(err,"Memory allocation failed.",160);return 0;}
    v->id=next_id++;copystr(v->reg,reg,sizeof v->reg);copystr(v->owner,owner,sizeof v->owner);copystr(v->type,type,sizeof v->type);copystr(v->zone,zone,sizeof v->zone);
    snprintf(v->slot,sizeof v->slot,"%s-%02d",v->zone,sn+1);v->entry_time=(long)time(NULL);
    snprintf(v->tracking_id,sizeof v->tracking_id,"PS-%06d-%08lX",v->id,(unsigned long)(time(NULL)^(++tracking_counter*2654435761u)^(unsigned long)rand()));
    v->next=vehicle_head;vehicle_head=v;slot_used[zi][sn]=1;bst_insert(v);btree_insert(v->id);append_file(v);total_parked++;
    char msg[160];snprintf(msg,sizeof msg,"Vehicle %s allocated to %s",v->reg,v->slot);log_activity(msg);
    copystr(slot,v->slot,8);*id=v->id;if(tracking)copystr(tracking,v->tracking_id,25);return 1;
}
static void rewrite_active_file(void){
    FILE*f=fopen("../data/vehicles.txt","w");if(!f)return;
    for(Vehicle*v=vehicle_head;v;v=v->next)
        fprintf(f,"%d|%s|%s|%s|%s|%s|%ld|%s\n",v->id,v->reg,v->owner,v->type,v->zone,v->slot,v->entry_time,v->tracking_id);
    fclose(f);
}
int exit_vehicle(const char*reg,double*charge){
    Vehicle **p=&vehicle_head;while(*p&&strcmp((*p)->reg,reg))p=&(*p)->next;
    if(!*p)return 0;
    Vehicle*v=*p;double elapsed=difftime(time(NULL),(time_t)v->entry_time)/3600.0;
    int billable_hours=(int)elapsed;if(elapsed>(double)billable_hours)billable_hours++;if(billable_hours<1)billable_hours=1;
    *charge=billable_hours*PARKING_RATE_PER_HOUR;
    *p=v->next;int zi=zone_index(v->zone);int sn=atoi(v->slot+2);
    if(zi>=0&&sn>=1&&sn<=SLOTS_PER_ZONE)slot_used[zi][sn-1]=0;
    bst_delete(reg);btree_delete(v->id);
    FILE*f=fopen("../data/history.txt","a");if(f){long exited=(long)time(NULL);fprintf(f,"%d|%s|%s|%s|%ld|%ld|%ld|%.2f\n",v->id,v->reg,v->owner,v->slot,v->entry_time,exited,exited-v->entry_time,*charge);fclose(f);}
    char msg[160];snprintf(msg,sizeof msg,"Vehicle %s exited; bill Rs. %.2f",v->reg,*charge);log_activity(msg);total_exited++;free(v);
    rewrite_active_file();return 1;
}
void print_vehicles_json(char*out,unsigned long cap){
    size_t used=0;used+=(size_t)snprintf(out+used,cap-used,"[");int first=1;
    for(Vehicle*v=vehicle_head;v&&used<cap-240;v=v->next){used+=(size_t)snprintf(out+used,cap-used,"%s{\"id\":%d,\"reg\":\"%s\",\"owner\":\"%s\",\"type\":\"%s\",\"zone\":\"%s\",\"slot\":\"%s\",\"entry_time\":%ld,\"tracking_id\":\"%s\"}",first?"":",",v->id,v->reg,v->owner,v->type,v->zone,v->slot,v->entry_time,v->tracking_id);first=0;}
    snprintf(out+used,cap-used,"]");
}
void print_slots_json(char*out,unsigned long cap){
    size_t used=0;int first=1;used+=(size_t)snprintf(out+used,cap-used,"[");
    const char zones[]={'A','B','C'};
    for(int z=0;z<ZONE_COUNT;z++)for(int i=0;i<SLOTS_PER_ZONE;i++){
        char slot[8];snprintf(slot,sizeof slot,"%c-%02d",zones[z],i+1);
        used+=(size_t)snprintf(out+used,cap-used,"%s{\"slot\":\"%s\",\"zone\":\"%c\",\"occupied\":%s}",first?"":",",slot,zones[z],slot_used[z][i]?"true":"false");first=0;
    }
    snprintf(out+used,cap-used,"]");
}

/* FIFO waiting list: linked queue. Priority is retained for display and future policy. */
int add_waitlist(const char*reg,const char*owner,const char*type,int priority){
    if(!reg||!*reg||!owner||!*owner||find_vehicle(reg))return 0;
    for(WaitNode*q=wait_head;q;q=q->next)if(!strcmp(q->reg,reg))return 0;
    WaitNode*n=calloc(1,sizeof(*n));if(!n)return 0;
    copystr(n->reg,reg,sizeof n->reg);copystr(n->owner,owner,sizeof n->owner);copystr(n->type,type,sizeof n->type);
    n->priority=priority;n->requested_at=(long)time(NULL);
    if(wait_tail)wait_tail->next=n;else wait_head=n;wait_tail=n;
    char msg[160];snprintf(msg,sizeof msg,"%s added to the waiting queue",reg);log_activity(msg);return 1;
}
int promote_waitlist(char*reg,char*owner,char*type,char*zone,char*slot,int*id,char*tracking){
    if(!wait_head||zone_index(zone)<0)return 0;
    WaitNode*n=wait_head;char err[160]={0};
    if(!park_vehicle(n->reg,n->owner,n->type,zone,slot,err,id,tracking))return 0;
    wait_head=n->next;if(!wait_head)wait_tail=NULL;
    copystr(reg,n->reg,REG_LEN);copystr(owner,n->owner,OWNER_LEN);copystr(type,n->type,TYPE_LEN);free(n);return 1;
}
void print_waitlist_json(char*out,unsigned long cap){
    size_t u=0;u+=snprintf(out+u,cap-u,"[");int first=1;
    for(WaitNode*n=wait_head;n&&u<cap-160;n=n->next){u+=snprintf(out+u,cap-u,"%s{\"reg\":\"%s\",\"owner\":\"%s\",\"type\":\"%s\",\"priority\":%d,\"requested_at\":%ld}",first?"":",",n->reg,n->owner,n->type,n->priority,n->requested_at);first=0;}
    snprintf(out+u,cap-u,"]");
}
void print_activity_json(char*out,unsigned long cap){
    size_t u=0;u+=snprintf(out+u,cap-u,"[");int first=1;
    for(ActivityNode*n=activity_top;n&&u<cap-180;n=n->next){u+=snprintf(out+u,cap-u,"%s{\"message\":\"%s\",\"at\":%ld}",first?"":",",n->message,n->at);first=0;}
    snprintf(out+u,cap-u,"]");
}
void print_dsa_json(char*out,unsigned long cap){
    int q=0,a=0;for(WaitNode*n=wait_head;n;n=n->next)q++;for(ActivityNode*n=activity_top;n;n=n->next)a++;
    int a_count=0,b_count=0,c_count=0;for(Vehicle*v=vehicle_head;v;v=v->next){if(!strcmp(v->zone,"A"))a_count++;else if(!strcmp(v->zone,"B"))b_count++;else if(!strcmp(v->zone,"C"))c_count++;}
    snprintf(out,cap,"{\"capacity\":60,\"zone_capacity\":20,\"zone_a_occupied\":%d,\"zone_b_occupied\":%d,\"zone_c_occupied\":%d,\"active_linked_list_nodes\":%d,\"bst_index\":\"registration number\",\"btree_index\":\"numeric vehicle IDs (insert/search/delete)\",\"waiting_queue\":%d,\"activity_stack\":%d,\"total_parked\":%lu,\"total_exited\":%lu,\"binary_search\":\"merge sort + binary search\"}",a_count,b_count,c_count,active_count(),q,a,total_parked,total_exited);
}

/* Weighted graph + Dijkstra shortest path to one of the 60 exact parking bays.
   Nodes 0-9 are entrance/lobby/corridors/ramps/zone gates; nodes 10-69 are bays. */
void build_route_json(const char*zone,const char*slot,char*out,unsigned long cap){
    enum { BASE=10, BAY_COUNT=60, N=BASE+BAY_COUNT };
    const int INF=1000000;
    int g[N][N]={0};
    g[0][1]=g[1][0]=2;
    g[1][2]=g[2][1]=2;
    g[2][7]=g[7][2]=2;
    g[2][3]=g[3][2]=3;
    g[3][4]=g[4][3]=2;
    g[4][8]=g[8][4]=2;
    g[4][5]=g[5][4]=3;
    g[5][6]=g[6][5]=2;
    g[6][9]=g[9][6]=2;
    const char zones[]={'A','B','C'};
    int zi=!strcmp(zone,"A")?0:!strcmp(zone,"B")?1:2;
    int bay=1;
    if(slot&&*slot){const char*dash=strchr(slot,'-');if(dash)bay=atoi(dash+1);}
    if(bay<1||bay>SLOTS_PER_ZONE)bay=1;
    int bay_node=BASE+zi*SLOTS_PER_ZONE+(bay-1);
    int gate=7+zi;
    int aisle=1+(bay-1)/5;
    int branch=1+((bay-1)%5);
    g[gate][bay_node]=g[bay_node][gate]=aisle+branch;
    int dist[N],prev[N],used[N]={0};
    for(int i=0;i<N;i++){dist[i]=INF;prev[i]=-1;}
    dist[0]=0;
    for(int k=0;k<N;k++){
        int u=-1;
        for(int i=0;i<N;i++)if(!used[i]&&(u<0||dist[i]<dist[u]))u=i;
        if(u<0||dist[u]==INF)break;
        used[u]=1;
        for(int v=0;v<N;v++)if(g[u][v]&&dist[u]+g[u][v]<dist[v]){
            dist[v]=dist[u]+g[u][v];prev[v]=u;
        }
    }
    int path[N],len=0;
    for(int v=bay_node;v!=-1&&len<N;v=prev[v])path[len++]=v;
    const char*names[BASE]={"Main Entrance","Reception Lobby","Ground Floor Corridor",
        "Ramp to First Floor","First Floor Corridor","Ramp to Second Floor",
        "Second Floor Corridor","Zone A Gate · Ground Floor","Zone B Gate · First Floor",
        "Zone C Gate · Second Floor"};
    size_t u=0;
    u+=(size_t)snprintf(out+u,cap-u,"{\"zone\":\"%s\",\"slot\":\"%c-%02d\",\"distance_units\":%d,\"algorithm\":\"Dijkstra on weighted graph with 60 bay vertices\",\"steps\":[",zone,zones[zi],bay,dist[bay_node]);
    for(int i=len-1;i>=0;i--){
        char step[80];
        if(path[i]>=BASE)snprintf(step,sizeof step,"Parking Bay %c-%02d",zones[(path[i]-BASE)/SLOTS_PER_ZONE],((path[i]-BASE)%SLOTS_PER_ZONE)+1);
        else snprintf(step,sizeof step,"%s",names[path[i]]);
        u+=(size_t)snprintf(out+u,cap-u,"%s\"%s\"",i==len-1?"":",",step);
    }
    snprintf(out+u,cap-u,"]}");
}
