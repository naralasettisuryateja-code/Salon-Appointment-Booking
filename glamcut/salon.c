/* ============================================================
 *  GLAMCUT - Salon Appointment & Billing System  (C, terminal)
 *  1) Store services (price + time)   2) Book in a free slot
 *  3) Cancel / change appointment     4) Bill + day sale
 *  Level-up: free slots of every stylist (visual grid)
 * ============================================================ */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#ifdef _WIN32
#include <windows.h>
#endif

#define MAX_SERVICES 30
#define MAX_APPTS    200
#define N_STYLISTS   4
#define OPEN_MIN     (10*60)      /* shop opens 10:00  */
#define SLOT_MIN     30           /* one slot = 30 min */
#define N_SLOTS      20           /* 10:00 - 20:00     */
#define GST          0.05
#define DATA_FILE    "glamcut.dat"

#define RST "\033[0m"
#define BLD "\033[1m"
#define RED "\033[91m"
#define GRN "\033[92m"
#define YEL "\033[93m"
#define MAG "\033[95m"
#define CYN "\033[96m"
#define DIM "\033[2m"

typedef struct { char name[32]; int price; int mins; } Service;
typedef struct {
    int id, active, billed;
    char customer[32], phone[16];
    int service, stylist, start, slots;
} Appt;

static Service svc[MAX_SERVICES]; static int nSvc = 0;
static Appt    ap[MAX_APPTS];     static int nAp = 0, nextId = 1001;
static int     sched[N_STYLISTS][N_SLOTS];   /* 0 = free, else appt id */
static const char *stylist[N_STYLISTS] = {"Aarav","Meera","Kabir","Sana"};

/* ---------- helpers ---------- */
static void line(const char *c, int n){ while(n--) printf("%s", c); }
static void pause_(void){ printf(DIM "\n  Press Enter to continue..." RST); char b[16]; fgets(b,8,stdin); }
static void readStr(const char *p, char *o, int n){
    for(;;){ printf("  %s%s%s: ", CYN, p, RST);
        if(!fgets(o,n,stdin)){ o[0]=0; return; }
        o[strcspn(o,"\n")]=0; if(o[0]) return;
        printf(RED "  Cannot be empty.\n" RST); }
}
static int readInt(const char *p, int lo, int hi){
    char b[64]; long v; char *e;
    for(;;){ printf("  %s%s%s: ", CYN, p, RST);
        if(!fgets(b,64,stdin)) return lo;
        v = strtol(b,&e,10);
        if(e!=b && (*e=='\n'||*e==0) && v>=lo && v<=hi) return (int)v;
        printf(RED "  Enter a number between %d and %d.\n" RST, lo, hi); }
}
static void tstr(int slot, char *o){ int m=OPEN_MIN+slot*SLOT_MIN; sprintf(o,"%02d:%02d",m/60,m%60); }
static int slotsFor(int mins){ return (mins+SLOT_MIN-1)/SLOT_MIN; }
static Appt *findAppt(int id){ for(int i=0;i<nAp;i++) if(ap[i].id==id && ap[i].active) return &ap[i]; return NULL; }

static void banner(const char *title){
    printf("\033[2J\033[H");
    printf(MAG BLD "\n  ╔"); line("═",54); printf("╗\n");
    printf("  ║  ✂  G L A M C U T   S A L O N   M A N A G E R  ✂   ║\n");
    printf("  ╚"); line("═",54); printf("╝\n" RST);
    printf(YEL BLD "\n  ▌ %s\n" RST, title);
    printf(DIM "  "); line("─",56); printf("\n" RST);
}

/* ---------- storage ---------- */
static void save(void){
    FILE *f=fopen(DATA_FILE,"wb"); if(!f) return;
    fwrite(&nSvc,sizeof nSvc,1,f); fwrite(svc,sizeof svc,1,f);
    fwrite(&nAp,sizeof nAp,1,f);   fwrite(ap,sizeof ap,1,f);
    fwrite(&nextId,sizeof nextId,1,f); fwrite(sched,sizeof sched,1,f);
    fclose(f);
}
static void seed(void){
    const Service d[] = {{"Haircut",300,30},{"Hair Spa",900,60},{"Facial",700,60},
                         {"Beard Trim",150,30},{"Hair Colour",1500,90},{"Manicure",400,45}};
    nSvc=6; memcpy(svc,d,sizeof d);
}
static void load(void){
    FILE *f=fopen(DATA_FILE,"rb");
    if(f){
        int ok = fread(&nSvc,sizeof nSvc,1,f)==1 && fread(svc,sizeof svc,1,f)==1 &&
                 fread(&nAp,sizeof nAp,1,f)==1   && fread(ap,sizeof ap,1,f)==1 &&
                 fread(&nextId,sizeof nextId,1,f)==1 && fread(sched,sizeof sched,1,f)==1;
        fclose(f); if(ok) return;
    }
    nSvc=nAp=0; nextId=1001; memset(sched,0,sizeof sched); seed();
}

/* ---------- FUNCTION 1: services ---------- */
static void listServices(void){
    printf(BLD "\n   #   %-20s %8s   %8s\n" RST, "Service","Price(Rs)","Time");
    printf("  "); line("─",50); printf("\n");
    for(int i=0;i<nSvc;i++)
        printf("  " GRN "%2d" RST "   %-20s %8d   %5d min\n", i+1, svc[i].name, svc[i].price, svc[i].mins);
}
static void manageServices(void){
    for(;;){
        banner("1 · SERVICES  (store price & time)");
        listServices();
        printf("\n  [1] Add service   [2] Edit service   [0] Back\n\n");
        int c=readInt("Choice",0,2);
        if(c==0) return;
        if(c==1){
            if(nSvc>=MAX_SERVICES){ printf(RED "  Service list full.\n" RST); pause_(); continue; }
            Service *s=&svc[nSvc];
            readStr("Service name",s->name,32);
            s->price=readInt("Price (Rs)",1,100000);
            s->mins =readInt("Time needed (minutes)",5,300);
            nSvc++; save(); printf(GRN "  ✔ Service saved!\n" RST); pause_();
        } else {
            int i=readInt("Service number",1,nSvc)-1;
            svc[i].price=readInt("New price (Rs)",1,100000);
            svc[i].mins =readInt("New time (minutes)",5,300);
            save(); printf(GRN "  ✔ Updated!\n" RST); pause_();
        }
    }
}

/* ---------- LEVEL UP: free-slot grid ---------- */
static void showGrid(void){
    printf("\n         ");
    for(int s=0;s<N_SLOTS;s+=2){ printf(BLD "%02d:00 " RST, (OPEN_MIN+s*SLOT_MIN)/60); }
    printf("\n");
    for(int t=0;t<N_STYLISTS;t++){
        printf("  " CYN BLD "%-6s" RST " ", stylist[t]);
        for(int s=0;s<N_SLOTS;s++)
            printf(sched[t][s] ? RED "██" RST : GRN "██" RST);
        int free_=0; for(int s=0;s<N_SLOTS;s++) if(!sched[t][s]) free_++;
        printf("  " DIM "%2d free" RST "\n", free_);
    }
    printf("\n  " GRN "██" RST " free    " RED "██" RST " booked    (each block = %d min)\n", SLOT_MIN);
}
static void showFreeSlots(void){
    banner("5 · FREE SLOTS OF EVERY STYLIST");
    showGrid();
    printf(BLD "\n  Free time ranges:\n" RST);
    for(int t=0;t<N_STYLISTS;t++){
        printf("  " CYN "%-6s" RST ": ", stylist[t]);
        int s=0, any=0;
        while(s<N_SLOTS){
            if(!sched[t][s]){ int e=s; while(e<N_SLOTS && !sched[t][e]) e++;
                char a[16],b[16]; tstr(s,a);
                int m=OPEN_MIN+e*SLOT_MIN; sprintf(b,"%02d:%02d",m/60,m%60);
                printf(GRN "[%s-%s] " RST,a,b); any=1; s=e; }
            else s++;
        }
        if(!any) printf(RED "fully booked" RST);
        printf("\n");
    }
    pause_();
}

/* ---------- FUNCTION 2: book ---------- */
static int isFree(int t,int start,int n){
    if(start<0||start+n>N_SLOTS) return 0;
    for(int i=0;i<n;i++) if(sched[t][start+i]) return 0;
    return 1;
}
static void placeAppt(Appt *a,int id){ for(int i=0;i<a->slots;i++) sched[a->stylist][a->start+i]=id; }
static void clearAppt(Appt *a){ for(int i=0;i<a->slots;i++) sched[a->stylist][a->start+i]=0; }

static int pickTime(int t,int n){   /* returns start slot or -1 */
    printf("\n  Available start times for " CYN "%s" RST ": ", stylist[t]);
    int any=0;
    for(int s=0;s<N_SLOTS;s++) if(isFree(t,s,n)){ char b[16]; tstr(s,b); printf(GRN "%s " RST,b); any=1; }
    if(!any){ printf(RED "none (fully booked for this service)\n" RST); return -1; }
    printf("\n");
    int h=readInt("Start hour (24h, e.g. 14)",OPEN_MIN/60,(OPEN_MIN+N_SLOTS*SLOT_MIN)/60-1);
    int m=readInt("Start minute (0 or 30)",0,59);
    int s=((h*60+m)-OPEN_MIN)/SLOT_MIN;
    if(((h*60+m)-OPEN_MIN)%SLOT_MIN || !isFree(t,s,n)){
        printf(RED "  ✘ That slot is not free. Choose from the list.\n" RST); return -1; }
    return s;
}
static void bookAppt(void){
    banner("2 · BOOK AN APPOINTMENT");
    if(nAp>=MAX_APPTS){ printf(RED "  Appointment book full.\n" RST); pause_(); return; }
    listServices();
    int sv=readInt("\n  Service number",1,nSvc)-1;
    int n=slotsFor(svc[sv].mins);
    showGrid();
    printf("\n"); for(int t=0;t<N_STYLISTS;t++) printf("  [%d] %s", t+1, stylist[t]); printf("\n");
    int t=readInt("Stylist",1,N_STYLISTS)-1;
    int s=pickTime(t,n);
    if(s<0){ pause_(); return; }
    Appt *a=&ap[nAp++]; memset(a,0,sizeof *a);
    readStr("Customer name",a->customer,32);
    readStr("Phone",a->phone,16);
    a->id=nextId++; a->active=1; a->service=sv; a->stylist=t; a->start=s; a->slots=n;
    placeAppt(a,a->id); save();
    char b[16]; tstr(s,b);
    printf(GRN BLD "\n  ✔ Booked!  ID %d  |  %s with %s at %s\n" RST, a->id, svc[sv].name, stylist[t], b);
    pause_();
}

/* ---------- FUNCTION 3: cancel / change ---------- */
static void listAppts(int pendingOnly){
    printf(BLD "\n   ID    %-14s %-14s %-7s %-6s %s\n" RST,"Customer","Service","Stylist","Time","Status");
    printf("  "); line("─",62); printf("\n");
    int c=0;
    for(int i=0;i<nAp;i++){ Appt *a=&ap[i];
        if(!a->active || (pendingOnly && a->billed)) continue;
        char b[16]; tstr(a->start,b);
        printf("  %d  %-14s %-14s %-7s %-6s %s\n",a->id,a->customer,svc[a->service].name,
               stylist[a->stylist],b, a->billed? GRN "PAID" RST : YEL "BOOKED" RST); c++; }
    if(!c) printf(DIM "  (no appointments)\n" RST);
}
static void cancelChange(void){
    banner("3 · CANCEL OR CHANGE AN APPOINTMENT");
    listAppts(1);
    int id=readInt("\n  Appointment ID (0 = back)",0,999999);
    if(!id) return;
    Appt *a=findAppt(id);
    if(!a || a->billed){ printf(RED "  ✘ No such pending appointment.\n" RST); pause_(); return; }
    printf("\n  [1] Cancel   [2] Change stylist/time   [0] Back\n\n");
    int c=readInt("Choice",0,2);
    if(c==1){ clearAppt(a); a->active=0; save(); printf(GRN "  ✔ Appointment %d cancelled. Slot is free again.\n" RST,id); }
    else if(c==2){
        clearAppt(a);                       /* free old slot so it can be re-picked */
        showGrid();
        printf("\n"); for(int t=0;t<N_STYLISTS;t++) printf("  [%d] %s", t+1, stylist[t]); printf("\n");
        int t=readInt("New stylist",1,N_STYLISTS)-1;
        int s=pickTime(t,a->slots);
        if(s<0){ placeAppt(a,a->id); printf(YEL "  Change aborted - old booking kept.\n" RST); }
        else { a->stylist=t; a->start=s; placeAppt(a,a->id); save();
               char b[16]; tstr(s,b); printf(GRN "  ✔ Moved to %s at %s.\n" RST,stylist[t],b); }
    }
    pause_();
}

/* ---------- FUNCTION 4: bill + day sale ---------- */
static void printBill(Appt *a){
    Service *s=&svc[a->service]; char t1[16],t2[16]; tstr(a->start,t1);
    int m=OPEN_MIN+(a->start+a->slots)*SLOT_MIN; sprintf(t2,"%02d:%02d",m/60,m%60);
    double tax=s->price*GST;
    printf(YEL "\n  ┌"); line("─",40); printf("┐\n");
    printf("  │" BLD "        ✂  GLAMCUT SALON  ✂             " RST YEL "│\n");
    printf("  │" RST "            TAX INVOICE                 " YEL "│\n");
    printf("  ├"); line("─",40); printf("┤" RST "\n");
    printf("  " YEL "│" RST " Bill No : %-28d " YEL "│\n",a->id);
    printf("  │" RST " Customer: %-28s " YEL "│\n",a->customer);
    printf("  │" RST " Stylist : %-28s " YEL "│\n",stylist[a->stylist]);
    printf("  │" RST " Time    : %s - %-21s " YEL "│\n",t1,t2);
    printf("  ├"); line("─",40); printf("┤" RST "\n");
    printf("  " YEL "│" RST " %-24s Rs %9.2f " YEL "│\n",s->name,(double)s->price);
    printf("  " YEL "│" RST " %-24s Rs %9.2f " YEL "│\n","GST @ 5%",tax);
    printf("  " YEL "├"); line("─",40); printf("┤" RST "\n");
    printf("  " YEL "│" RST BLD " %-24s Rs %9.2f " RST YEL "│\n","TOTAL",s->price+tax);
    printf("  └"); line("─",40); printf("┘\n" RST);
    printf(MAG "        Thank you! Visit again ♥\n" RST);
}
static void daySale(void){
    double tot=0, per[N_STYLISTS]={0}; int cnt=0, pend=0;
    for(int i=0;i<nAp;i++){ Appt *a=&ap[i]; if(!a->active) continue;
        if(a->billed){ double v=svc[a->service].price*(1+GST); tot+=v; per[a->stylist]+=v; cnt++; }
        else pend++; }
    printf(BLD "\n  📊 DAY SALE SUMMARY\n" RST); printf("  "); line("─",40); printf("\n");
    for(int t=0;t<N_STYLISTS;t++) printf("  %-8s Rs %10.2f\n",stylist[t],per[t]);
    printf("  "); line("─",40); printf("\n");
    printf("  Bills paid      : " GRN "%d\n" RST,cnt);
    printf("  Pending bookings: " YEL "%d\n" RST,pend);
    printf(BLD "  TOTAL SALE      : " GRN "Rs %.2f (incl. GST)\n" RST,tot);
}
static void billing(void){
    banner("4 · BILL & DAY SALE");
    printf("\n  [1] Print bill for an appointment   [2] Day sale report   [0] Back\n\n");
    int c=readInt("Choice",0,2);
    if(c==1){
        listAppts(1);
        int id=readInt("\n  Appointment ID (0 = back)",0,999999); if(!id) return;
        Appt *a=findAppt(id);
        if(!a||a->billed){ printf(RED "  ✘ No such pending appointment.\n" RST); pause_(); return; }
        printBill(a); a->billed=1; save();
    } else if(c==2) daySale();
    if(c) pause_();
}

/* ---------- main ---------- */
int main(void){
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    HANDLE h=GetStdHandle(STD_OUTPUT_HANDLE); DWORD m=0; GetConsoleMode(h,&m);
    SetConsoleMode(h,m|0x0004);
#endif
    load();
    for(;;){
        banner("MAIN MENU");
        printf("\n   " GRN "[1]" RST " Services  (store price & time)\n");
        printf("   " GRN "[2]" RST " Book an appointment\n");
        printf("   " GRN "[3]" RST " Cancel / change appointment\n");
        printf("   " GRN "[4]" RST " Print bill & day sale\n");
        printf("   " MAG "[5]" RST " ★ Free slots of every stylist\n");
        printf("   " RED "[0]" RST " Exit\n\n");
        switch(readInt("Your choice",0,5)){
            case 1: manageServices(); break;
            case 2: bookAppt(); break;
            case 3: cancelChange(); break;
            case 4: billing(); break;
            case 5: showFreeSlots(); break;
            case 0: save(); printf(MAG "\n  Goodbye! ✂\n\n" RST); return 0;
        }
    }
}
