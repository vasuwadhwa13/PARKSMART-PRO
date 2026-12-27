#include "parking.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET socket_t;
#define CLOSESOCK closesocket
#else
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
typedef int socket_t;
#define CLOSESOCK close
#endif

static void send_json(socket_t c,int status,const char*body){
    char h[512];const char*msg=status==200?"OK":status==201?"Created":status==400?"Bad Request":status==404?"Not Found":status==401?"Unauthorized":status==409?"Conflict":status==202?"Accepted":"Internal Server Error";
    int n=(int)strlen(body);snprintf(h,sizeof h,"HTTP/1.1 %d %s\r\nContent-Type: application/json; charset=utf-8\r\nAccess-Control-Allow-Origin: *\r\nAccess-Control-Allow-Methods: GET, POST, OPTIONS\r\nAccess-Control-Allow-Headers: Content-Type, X-Admin-Session\r\nContent-Length: %d\r\nConnection: close\r\n\r\n",status,msg,n);
    send(c,h,(int)strlen(h),0);send(c,body,n,0);
}
static void field(const char*json,const char*key,char*out,size_t cap){
    char pat[64];snprintf(pat,sizeof pat,"\"%s\"",key);const char*p=strstr(json,pat);if(!p){*out=0;return;}p=strchr(p,':');if(!p){*out=0;return;}p++;while(*p&&isspace((unsigned char)*p))p++;
    if(*p!='"'){*out=0;return;}p++;size_t i=0;while(*p&&*p!='"'&&i+1<cap){if(*p=='\\'&&p[1])p++;out[i++]=*p++;}out[i]=0;
}
static char admin_session[80] = "";

static void normalize_tracking(const char *src,char *dst,size_t cap){
    size_t j=0;
    for(size_t i=0;src&&src[i]&&j+1<cap;i++){
        unsigned char c=(unsigned char)src[i];
        if(c=='&'||c=='\r'||c=='\n'||c==' '||c=='\t')break;
        if(c=='-'||c=='_')continue;
        dst[j++]=(char)toupper(c);
    }
    dst[j]=0;
}
static int queue_position(void){int n=0;for(WaitNode*q=wait_head;q;q=q->next)n++;return n;}

static int is_admin_request(const char *req){
    const char *p=strstr(req,"X-Admin-Session:");
    if(!p||!admin_session[0])return 0;
    p+=16;while(*p==' '||*p=='\t')p++;
    char value[80]={0};size_t i=0;
    while(*p&&*p!='\r'&&*p!='\n'&&i<sizeof(value)-1)value[i++]=*p++;
    return strcmp(value,admin_session)==0;
}
static void handle(socket_t c){
    char req[8192]={0},body[4096]={0},out[24000]={0};
    size_t used=0,header_size=0;int content_length=0;
    while(used<sizeof(req)-1){
        int got=(int)recv(c,req+used,(int)(sizeof(req)-1-used),0);if(got<=0)return;used+=(size_t)got;req[used]=0;
        char *header_end=strstr(req,"\r\n\r\n");
        if(header_end&&!header_size){header_size=(size_t)(header_end-req)+4;char *cl=strstr(req,"Content-Length:");if(cl)sscanf(cl+15,"%d",&content_length);}
        if(header_size&&used>=header_size+(size_t)(content_length>0?content_length:0))break;
    }
    char method[8]={0},path[512]={0};sscanf(req,"%7s %511s",method,path);
    char *b=strstr(req,"\r\n\r\n");if(b){size_t body_len=used-(size_t)(b+4-req);if(body_len>=sizeof(body))body_len=sizeof(body)-1;memcpy(body,b+4,body_len);body[body_len]=0;}
    
    if(!strcmp(path,"/api/admin/login")&&!strcmp(method,"POST")){
        char pin[64]={0};field(body,"pin",pin,sizeof pin);
        const char *expected=getenv("PARKSMART_ADMIN_PIN");if(!expected||!*expected)expected="246810";
        if(strcmp(pin,expected)!=0){send_json(c,401,"{\"error\":\"Invalid administrator PIN.\"}");return;}
        snprintf(admin_session,sizeof admin_session,"ADM-%lu-%u",(unsigned long)time(NULL),(unsigned)rand());
        snprintf(out,sizeof out,"{\"session\":\"%s\",\"role\":\"admin\"}",admin_session);send_json(c,200,out);return;
    }
    if(!strncmp(path,"/api/customer?",14)){
        char raw[96]={0},tracking[64]={0};const char*q=strstr(path,"tracking=");
        if(q)snprintf(raw,sizeof raw,"%s",q+9);
        normalize_tracking(raw,tracking,sizeof tracking);
        Vehicle*v=NULL;
        for(Vehicle*x=vehicle_head;x;x=x->next){char canonical[64];normalize_tracking(x->tracking_id,canonical,sizeof canonical);if(!strcmp(canonical,tracking)){v=x;break;}}
        if(!v){send_json(c,404,"{\"error\":\"Tracking ID not found. Check the ID, remove accidental spaces, or ask the parking administrator.\"}");return;}
        long elapsed=(long)difftime(time(NULL),(time_t)v->entry_time);
        int hours=(int)((elapsed+3599)/3600);if(hours<1)hours=1;
        snprintf(out,sizeof out,"{\"id\":%d,\"reg\":\"%s\",\"owner\":\"%s\",\"type\":\"%s\",\"zone\":\"%s\",\"slot\":\"%s\",\"entry_time\":%ld,\"elapsed_seconds\":%ld,\"billable_hours\":%d,\"current_charge\":%.2f,\"next_charge_at\":%ld,\"rate_per_hour\":%.2f}",
            v->id,v->reg,v->owner,v->type,v->zone,v->slot,v->entry_time,elapsed,hours,hours*PARKING_RATE_PER_HOUR,v->entry_time+(long)hours*3600,PARKING_RATE_PER_HOUR);
        send_json(c,200,out);return;
    }


    if(!strcmp(path,"/api/customer/checkout")&&!strcmp(method,"POST")){
        char raw[96]={0},tracking[64]={0};field(body,"tracking_id",raw,sizeof raw);
        normalize_tracking(raw,tracking,sizeof tracking);
        Vehicle *departing=NULL;
        for(Vehicle*x=vehicle_head;x;x=x->next){char canonical[64];normalize_tracking(x->tracking_id,canonical,sizeof canonical);if(!strcmp(canonical,tracking)){departing=x;break;}}
        if(!departing){send_json(c,404,"{\"error\":\"This tracking ID has no active parking session. It may already have checked out.\"}");return;}
        char reg[REG_LEN]={0},slot[8]={0},owner[OWNER_LEN]={0};snprintf(reg,sizeof reg,"%s",departing->reg);snprintf(slot,sizeof slot,"%s",departing->slot);snprintf(owner,sizeof owner,"%s",departing->owner);
        long entry=departing->entry_time,exit_at=(long)time(NULL),elapsed=exit_at-entry;
        int hours=(int)((elapsed+3599)/3600);if(hours<1)hours=1;
        double charge=0;
        if(!exit_vehicle(reg,&charge)){send_json(c,409,"{\"error\":\"Could not complete checkout. Please contact the parking administrator.\"}");return;}
        snprintf(out,sizeof out,"{\"reg\":\"%s\",\"owner\":\"%s\",\"slot\":\"%s\",\"entry_time\":%ld,\"exit_time\":%ld,\"duration_seconds\":%ld,\"billable_hours\":%d,\"charge\":%.2f,\"released\":true}",reg,owner,slot,entry,exit_at,elapsed,hours,charge);
        send_json(c,200,out);return;
    }
    if(!strcmp(path,"/api/customer/enroll")&&!strcmp(method,"POST")){
        char reg[REG_LEN]={0},owner[OWNER_LEN]={0},type[TYPE_LEN]={0},zone[ZONE_LEN]={0};
        char slot[8]={0},err[160]={0},tracking[25]={0};int id=0,parked=0;
        field(body,"reg",reg,sizeof reg);field(body,"owner",owner,sizeof owner);field(body,"type",type,sizeof type);field(body,"zone",zone,sizeof zone);
        if(!reg[0]||!owner[0]){send_json(c,400,"{\"error\":\"Vehicle registration and owner name are required.\"}");return;}
        if(!strcmp(zone,"ANY")){
            const char*zones[]={"A","B","C"};
            for(int i=0;i<3&&!parked;i++)parked=park_vehicle(reg,owner,type,zones[i],slot,err,&id,tracking);
        }else if(!strcmp(zone,"A")||!strcmp(zone,"B")||!strcmp(zone,"C")){
            parked=park_vehicle(reg,owner,type,zone,slot,err,&id,tracking);
        }else{send_json(c,400,"{\"error\":\"Choose a valid parking zone.\"}");return;}
        if(parked){snprintf(out,sizeof out,"{\"status\":\"parked\",\"id\":%d,\"slot\":\"%s\",\"tracking_id\":\"%s\",\"entry_time\":%ld}",id,slot,tracking,(long)time(NULL));send_json(c,201,out);return;}
        if(strstr(err,"already")||strstr(err,"duplicate")||find_vehicle(reg)){snprintf(out,sizeof out,"{\"error\":\"%s\"}",err[0]?err:"This vehicle is already registered.");send_json(c,409,out);return;}
        if(add_waitlist(reg,owner,type,0)){
            unsigned ticket=(unsigned)rand();snprintf(out,sizeof out,"{\"status\":\"waiting\",\"queue_position\":%d,\"ticket_id\":\"WQ-%06u\",\"message\":\"All selected parking spaces are full. You have joined the waiting queue.\"}",queue_position(),ticket);send_json(c,201,out);return;
        }
        snprintf(out,sizeof out,"{\"error\":\"%s\"}",err[0]?err:"Could not register this vehicle. It may already be in the queue.");send_json(c,400,out);return;
    }
    if(!strncmp(path,"/api/public/overview",20)){
        char slots[10000],queue[10000];int qcount=0;size_t u=0;
        print_slots_json(slots,sizeof slots);
        u+=(size_t)snprintf(queue+u,sizeof(queue)-u,"[");
        int first=1,pos=0;
        for(WaitNode*n=wait_head;n&&u<sizeof(queue)-180;n=n->next){
            pos++;qcount++;
            u+=(size_t)snprintf(queue+u,sizeof(queue)-u,"%s{\"position\":%d,\"requested_at\":%ld}",first?"":",",pos,n->requested_at);
            first=0;
        }
        snprintf(queue+u,sizeof(queue)-u,"]");
        int occupied=active_count();
        snprintf(out,sizeof out,"{\"capacity\":60,\"occupied\":%d,\"available\":%d,\"waiting_count\":%d,\"zone_capacity\":20,\"slots\":%s,\"waiting_queue\":%s}",
            occupied,60-occupied,qcount,slots,queue);
        send_json(c,200,out);return;
    }
    if(!strncmp(path,"/api/route?",11)){char zone[8]={0},slot[8]={0};const char*q=strstr(path,"zone=");if(q)snprintf(zone,sizeof zone,"%.1s",q+5);q=strstr(path,"slot=");if(q)snprintf(slot,sizeof slot,"%.7s",q+5);if(strcmp(zone,"A")&&strcmp(zone,"B")&&strcmp(zone,"C")){send_json(c,400,"{\"error\":\"Invalid zone\"}");return;}build_route_json(zone,slot,out,sizeof out);send_json(c,200,out);return;}
    if(!strcmp(method,"OPTIONS")){send_json(c,200,"{}");return;}
    if(!is_admin_request(req)){send_json(c,401,"{\"error\":\"Administrator login required. Use the admin PIN to access management APIs.\"}");return;}

    if(!strncmp(path,"/api/dsa",8)){print_dsa_json(out,sizeof out);send_json(c,200,out);return;}
    if(!strncmp(path,"/api/activity",13)){print_activity_json(out,sizeof out);send_json(c,200,out);return;}
    if(!strncmp(path,"/api/id-search?",15)){const char*q=strstr(path,"id=");int id=q?atoi(q+3):0;Vehicle*v=find_vehicle_by_id_binary(id);if(v){snprintf(out,sizeof out,"{\"id\":%d,\"reg\":\"%s\",\"owner\":\"%s\",\"slot\":\"%s\",\"index\":\"B-Tree + Binary Search\"}",v->id,v->reg,v->owner,v->slot);send_json(c,200,out);}else send_json(c,404,"{\"error\":\"Vehicle ID not found in active index.\"}");return;}
    if(!strcmp(path,"/api/waitlist/promote")&&!strcmp(method,"POST")){char zone[8],reg[REG_LEN],owner[OWNER_LEN],type[TYPE_LEN],slot[8],tracking[25];int id=0;field(body,"zone",zone,sizeof zone);if(promote_waitlist(reg,owner,type,zone,slot,&id,tracking)){snprintf(out,sizeof out,"{\"id\":%d,\"reg\":\"%s\",\"slot\":\"%s\",\"tracking_id\":\"%s\"}",id,reg,slot,tracking);send_json(c,201,out);}else send_json(c,400,"{\"error\":\"Waiting list is empty or parking is full.\"}");return;}
    if(!strncmp(path,"/api/waitlist",13)){
        if(!strcmp(method,"GET")){print_waitlist_json(out,sizeof out);send_json(c,200,out);return;}
        if(!strcmp(method,"POST")){char reg[REG_LEN],owner[OWNER_LEN],type[TYPE_LEN];field(body,"reg",reg,sizeof reg);field(body,"owner",owner,sizeof owner);field(body,"type",type,sizeof type);if(add_waitlist(reg,owner,type,0))send_json(c,201,"{\"message\":\"Added to waiting list\"}");else send_json(c,400,"{\"error\":\"Could not add vehicle; check duplicate or required fields.\"}");return;}
    }
    if(!strncmp(path,"/api/vehicles",13)){
        print_vehicles_json(out,sizeof out);int count=active_count();char slots[10000];print_slots_json(slots,sizeof slots);
        int za=0,zb=0,zc=0;for(Vehicle*v=vehicle_head;v;v=v->next){if(!strcmp(v->zone,"A"))za++;else if(!strcmp(v->zone,"B"))zb++;else if(!strcmp(v->zone,"C"))zc++;}
        char result[40000];snprintf(result,sizeof result,"{\"capacity\":%d,\"occupied\":%d,\"available\":%d,\"rate_per_hour\":%.2f,\"zone_capacity\":20,\"zones\":{\"A\":%d,\"B\":%d,\"C\":%d},\"vehicles\":%s,\"slots\":%s}",MAX_SLOTS,count,MAX_SLOTS-count,PARKING_RATE_PER_HOUR,za,zb,zc,out,slots);send_json(c,200,result);return;
    }
    if(!strncmp(path,"/api/search?",12)){
        char reg[REG_LEN]={0};const char*p=strstr(path,"reg=");if(p)snprintf(reg,sizeof reg,"%s",p+4);for(char*q=reg;*q;q++)if(*q=='%')*q='_';
        Vehicle*v=find_vehicle(reg);if(!v){send_json(c,404,"{\"error\":\"Vehicle not found.\"}");return;}
        snprintf(out,sizeof out,"{\"id\":%d,\"reg\":\"%s\",\"owner\":\"%s\",\"type\":\"%s\",\"zone\":\"%s\",\"slot\":\"%s\",\"entry_time\":%ld}",v->id,v->reg,v->owner,v->type,v->zone,v->slot,v->entry_time);send_json(c,200,out);return;
    }
    if(!strcmp(path,"/api/park")&&!strcmp(method,"POST")){
        char reg[REG_LEN],owner[OWNER_LEN],type[TYPE_LEN],zone[ZONE_LEN],slot[8],err[160],tracking[25];int id;
        field(body,"reg",reg,sizeof reg);field(body,"owner",owner,sizeof owner);field(body,"type",type,sizeof type);field(body,"zone",zone,sizeof zone);
        if(park_vehicle(reg,owner,type,zone,slot,err,&id,tracking)){snprintf(out,sizeof out,"{\"id\":%d,\"slot\":\"%s\",\"tracking_id\":\"%s\",\"entry_time\":%ld}",id,slot,tracking,(long)time(NULL));send_json(c,201,out);}
        else{snprintf(out,sizeof out,"{\"error\":\"%s\"}",err);send_json(c,400,out);}return;
    }
    if(!strcmp(path,"/api/exit")&&!strcmp(method,"POST")){
        char reg[REG_LEN];double charge=0;field(body,"reg",reg,sizeof reg);
        Vehicle *departing=find_vehicle(reg);long entry=departing?departing->entry_time:0;
        long exit_at=(long)time(NULL),elapsed=entry?(exit_at-entry):0;
        int hours=(int)((elapsed+3599)/3600);if(hours<1)hours=1;
        char slot[8]={0},owner[OWNER_LEN]={0};if(departing){snprintf(slot,sizeof slot,"%s",departing->slot);snprintf(owner,sizeof owner,"%s",departing->owner);}
        if(exit_vehicle(reg,&charge)){snprintf(out,sizeof out,"{\"charge\":%.2f,\"rate_per_hour\":%.2f,\"entry_time\":%ld,\"exit_time\":%ld,\"duration_seconds\":%ld,\"billable_hours\":%d,\"slot\":\"%s\",\"owner\":\"%s\",\"released\":true}",charge,PARKING_RATE_PER_HOUR,entry,exit_at,elapsed,hours,slot,owner);send_json(c,200,out);}
        else send_json(c,404,"{\"error\":\"Vehicle not found.\"}");
        return;
    }
    send_json(c,404,"{\"error\":\"Endpoint not found.\"}");
}
int run_server(void){
#ifdef _WIN32
    WSADATA w;if(WSAStartup(MAKEWORD(2,2),&w)!=0){puts("Winsock startup failed");return 1;}
#endif
    socket_t s=socket(AF_INET,SOCK_STREAM,0);if(s<0){puts("Socket creation failed");return 1;}
    int opt=1;setsockopt(s,SOL_SOCKET,SO_REUSEADDR,(const char*)&opt,sizeof opt);
    const char *port_env=getenv("PORT");
    long port=port_env?strtol(port_env,NULL,10):8080;
    if(port<1||port>65535)port=8080;
    struct sockaddr_in a;memset(&a,0,sizeof a);a.sin_family=AF_INET;a.sin_port=htons((unsigned short)port);a.sin_addr.s_addr=htonl(INADDR_ANY);
    if(bind(s,(struct sockaddr*)&a,sizeof a)<0||listen(s,10)<0){printf("Could not bind port %ld.\n",port);CLOSESOCK(s);return 1;}
    printf("PARKSMART C server listening on 0.0.0.0:%ld\n",port);
    for(;;){socket_t c=accept(s,NULL,NULL);if(c<0)continue;handle(c);CLOSESOCK(c);}
    return 0;
}
