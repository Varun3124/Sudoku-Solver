#include <bits/stdc++.h>
using namespace std;
#define ll long long
#define F first
#define S second
#define pb push_back
#define sz(x) (ll)(x).size()
#define bits(x) __builtin_popcount(x)
typedef vector<ll> vll;
typedef vector<vector<ll>> vvll;

inline int bpos(int a){int p=0;while(a>1){p++;a>>=1;}return p;}

struct subReg;
struct Solver;

struct subReg {
    Solver* s = nullptr;
    int regid;
    array<int,10> filled={};// 9 cells in each subReg, id of subCell stored base-1 indexed
    array<int,10> prob_num={};// For each of 9 nums, what seq of cells is the num's occurance possible (cells in base-0 indexing)
    array<int,10> prob_cells={};// For each of 9 cells, what seq of nums can fill that cell (1 and 3 possible -> 2^1 + 2^3)base-0
    bool vldflg=1;

    void init_fill(Solver* s, int id);
    void prob_fill();
    void notice();
    
    void op1(int,int);
    void op2(int,int);
    void op5(int,int);

    inline bool rm_prob(int num, int cell){
        if(prob_cells[cell]&(1<<num)){
            prob_cells[cell]^=(1<<num);
            prob_num[num]^=(1<<cell);
            return 1;
        }
        return 0;
    }
    
    inline bool valid_prob(){
        if(!vldflg)return 0;
        for(int num=1;num<=9;num++) if((filled[num] && prob_num[num]) || !(filled[num] || prob_num[num]))return 0;
        return 1;
    }

};


struct Solver {
    vvll sudoku;
    array<subReg,9> sr; //Initialize subReg objects
    array<int,10> locofr={},locofc={}; //base-0 indexing of row/col
    stack<vector<int>> notice_st;
    map<vector<int>,bool> seen_notice;
    int rem=81,given=0,need_notice=(1<<9)-1;
    bool msgs=0;

    Solver *par_solver=nullptr;
    
    
    Solver(Solver *par, vvll sudoku){
        Solver::sudoku = sudoku;
        par_solver=par;
        
        //Fill sudoku structure into DS of each subReg
        for(int i=0;i<9;i++) sr[i].init_fill(this,i);
        
        //Fill probable nums in each cell (pencil fill)
        for(int i=0;i<9;i++) sr[i].prob_fill();
        
        //Initial round of pattern noticing in each subReg
        for(int i=0;i<9;i++) sr[i].notice();
    }
    
    bool start(){
        if(msgs)cout<<"Working with:"<<endl;
        if(msgs)prt_grid();
        
        //resolve all notices till no change occurs
        while(need_notice){
            // process remaining notices
            for(int sub=0;sub<9;sub++) if(need_notice&(1<<sub)) sr[sub].notice();
            need_notice=0;
            
            //process operations
            while(!notice_st.empty()){
                vector<int> cur=notice_st.top();
                notice_st.pop();
                seen_notice[cur]=1;
                switch(cur[0]){
                    case 1: sr[cur[1]].op1(cur[2],cur[3]);break;
                    case 2: sr[cur[1]].op2(cur[2],cur[3]);break;
                    case 5: sr[cur[1]].op5(cur[2],cur[3]);break;
                }
                if(!rem)break;
            }
        }
        if(msgs)cout<<"Halt..."<<endl;
        if(msgs)cout<<rem<<" cells left to be filled."<<endl;

        // Invalid sudoku structure -> prune node
        if(!valid()){
            //Exit with failure
            if(par_solver==nullptr)cout<<"Sadly, no soln for this sudoku exists..."<<endl;
            else cout<<"Invalid, trying again :("<<endl;
            return 0;
        }
        
        // Valid but incomplete -> Create child nodes
        else if(rem){
            //Search for 1st unfilled cell
            int reg,cell,r,c;
            for(int i=0;i<81;i++){
                if(!sudoku[i/9][i%9]) {r=i/9;c=i%9;reg=3*(r/3)+c/3;cell=3*(r%3)+c%3;break;}
            }
            vvll copy=sudoku;

            if(msgs)cout<<"Roadblock..."<<endl;
            
            //Create childs
            for(int num=1;num<=9;num++){
                if(!(sr[reg].prob_cells[cell]&(1<<num)))continue;
                copy[r][c]=num;

                if(msgs)cout<<"Guessing values of: "<<r<<" "<<c<<" to be "<<num<<endl;

                Solver child(this,copy);
                //Child found soln -> Exit with success 
                if(child.start()) return 1;
            }

            //No child found soln -> Exit with failure
            if(msgs){
                if(par_solver==nullptr)cout<<"Sadly, no soln for this sudoku exists..."<<endl;
                else cout<<"This route did not provide any result, trying again :("<<endl;
            }
            return 0;

        }

        // Valid and complete
        else{
            if(msgs)cout<<"Sudoku has been solved!!!"<<endl;
            prt_grid();

            //Exit with success
            return 1;
        }
    }

    inline bool valid(){
        for(int i=0;i<9;i++)if(!sr[i].valid_prob())return 0;
        return 1;
    }
    
    void prt_grid(){
        for(int i=0;i<9;i++){
            if(i%3==0 && i!=0)cout<<"------+-------+------\n";
            for(int j=0;j<9;j++){
                if(j%3==0 && j!=0)cout<<"| ";
                cout<<sudoku[i][j]<<" ";
            }
            cout<<endl;
        }
    }


};

void subReg::init_fill(Solver* ss, int id){
    s=ss;
    regid=id;
    int sr=regid/3,sc=regid%3;
    for(int i=3*sr;i<3*(sr+1);i++) for(int j=3*sc;j<3*(sc+1);j++){
        if(s->sudoku[i][j]==0)continue;
        filled[s->sudoku[i][j]]=3*(i-3*sr)+(j-3*sc)+1;
        s->rem--;
        s->locofr[s->sudoku[i][j]]|=(1<<i);
        s->locofc[s->sudoku[i][j]]|=(1<<j);
    }
    s->given=81-s->rem;
}

void subReg::prob_fill(){
    int sr=regid/3,sc=regid%3;
    for(int num=1;num<=9;num++){
        if(filled[num])continue;
        for(int i=0;i<3;i++)for(int j=0;j<3;j++){
            if(s->sudoku[3*sr+i][3*sc+j] || s->locofr[num]&(1<<(3*sr+i)) || s->locofc[num]&(1<<(3*sc+j)))continue;
            prob_cells[3*i+j]|=(1<<num);
            prob_num[num]|=(1<<(3*i+j));
        }
    }
}

void subReg::notice(){
    // match num seq of each cell (op-3)
    unordered_map<int,int> ncnt;
    for(int i=0;i<9;i++) if(prob_cells[i]){
        ncnt[prob_cells[i]]++;

        //Cell contains only 1 possible entry (op-1)
        if(bits(prob_cells[i])==1 && !s->seen_notice[{1,regid,bpos(prob_cells[i]),i}])
            s->notice_st.push({1,regid,bpos(prob_cells[i]),i});
    }
    for(auto k:ncnt) if(k.S==bits(k.F) && k.S!=1){
        int cseq=0;
        for(int cell=0;cell<9;cell++)if(prob_cells[cell]==k.F)cseq|=(1<<cell);
        if(!s->seen_notice[{5,regid,k.F,cseq}])s->notice_st.push({5,regid,k.F,cseq});
    }
    ncnt.clear();
    
    // match cell seq of each num (op-4)
    for(int num=1;num<=9;num++){
        if(!prob_num[num])continue;
        int p=prob_num[num];
        
        //Num has possibility of appearing in singke cell (op-1)
        if(bits(p)==1){
            if(!s->seen_notice[{1,regid,num,bpos(prob_num[num])}])s->notice_st.push({1,regid,num,bpos(prob_num[num])});
            break;
        }
        
        // 2 to 3 possibilities of a num in the same row/col (op-2)
        int dir=-1,d[2];
        for(int b=0;b<9;b++){
            if(!(p&(1<<b)))continue;
            if(dir==-1){d[0]=b/3;d[1]=b%3;dir=3;}
            else if(dir==3){
                if(d[0]==b/3)dir=1;
                else if(d[1]==b%3)dir=2;
                else dir=0;
            }
            else if(dir==1){if(d[0]!=b/3)dir=0;}
            else if(dir==2){if(d[1]!=b%3)dir=0;}
            else break;
        }
        if(dir-->0) if(!s->seen_notice[{2,regid,num,3*dir+d[dir]+1}])s->notice_st.push({2,regid,num,3*dir+d[dir]+1});
        
        //part of op-4
        ncnt[p]++;       
    }
    for(auto k:ncnt) if(k.S==bits(k.F)){
        int nseq=0;
        for(int num=1;num<=9;num++)if(prob_num[num]==k.F)nseq|=(1<<num);
        if(!s->seen_notice[{5,regid,nseq,k.F}])s->notice_st.push({5,regid,nseq,k.F});
    }
}


void subReg::op1(int num, int spot){
    int sr=3*(regid/3)+spot/3,sc=3*(regid%3)+spot%3;
    if(filled[num]){
        if(!s->sudoku[sr][sc])vldflg=0;
        return;
    }
    if(s->locofr[num]&(1<<sr) || s->locofc[num]&(1<<sc)){vldflg=0;return;}
    
    //Remove all probable numbers from that spot AND remove occurance of num from all other cells
    if(bits(prob_cells[spot])>1 || bits(prob_num[num])>1)s->need_notice|=(1<<(regid));
    prob_cells[spot]=0;prob_num[num]=0;
    for(int pn=1;pn<=9;pn++)prob_num[pn]^=(prob_num[pn]&(1<<spot));
    for(int pc=0;pc<9;pc++) prob_cells[pc]^=(prob_cells[pc]&(1<<num));
    
    //fill num
    filled[num]=spot+1;
    s->locofr[num]|=(1<<sr);
    s->locofc[num]|=(1<<sc);
    s->sudoku[sr][sc]=num;
    s->rem--;
    
    //trigger op-2 after filling
    s->notice_st.push({2,regid,num,4+spot%3});
    s->notice_st.push({2,regid,num,spot/3+1});
}

void subReg::op2(int num, int dir){
    int sr=regid/3,sc=regid%3;
    
    //Vertical prob removal
    if(dir>3) for(int i=0;i<3;i++){
        int reg=3*i+sc;
        if(regid==reg)continue;

        
        int col=dir-4;
        for(int row=0;row<3;row++) if(s->sr[reg].rm_prob(num,3*row+col)) s->need_notice|=(1<<reg);
    }

    //Horizontal prob removal
    else for(int j=0;j<3;j++){
        int reg=3*sr+j;
        if(regid==reg)continue;

        int row=dir-1;
        for(int col=0;col<3;col++) if(s->sr[reg].rm_prob(num,3*row+col)) s->need_notice|=(1<<reg);
    }
}

//Resolving op-3 and op-4 together
void subReg::op5(int nseq, int cseq){
    
    //Num in nseq can only possibly be in cseq and nums not in nseq cannot
    for(int num=1;num<=9;num++){
        int pr=prob_num[num];
        if(nseq&(1<<num))pr=cseq;
        else pr^=(pr&cseq);
        if(pr!=prob_num[num])s->need_notice|=(1<<regid);
        prob_num[num]=pr;
    }
    
    //Cell in cseq holds only nseq and cells not in cseq dont
    for(int cell=0;cell<9;cell++){
        int pr=prob_cells[cell];
        if(cseq&(1<<cell))pr=nseq;
        else pr^=(pr&nseq);
        if(pr!=prob_cells[cell])s->need_notice|=(1<<regid);
        prob_cells[cell]=pr;
    }
}


int main()
{
    vvll sudoku={
    {0,0,0,6,0,7,0,1,0},
    {0,0,9,0,0,0,5,0,0},
    {0,0,0,0,0,0,0,0,0},
    {6,0,0,0,5,0,4,0,0},
    {0,1,0,0,9,0,0,0,0},
    {7,8,0,0,0,0,0,0,0},
    {0,0,3,0,0,0,2,0,9},
    {0,0,0,8,0,0,0,0,0},
    {0,0,0,1,0,0,0,0,0}
    };

    

    Solver sudokuboi(nullptr,sudoku);

    sudokuboi.msgs=1; //Enable to show process of solving

    sudokuboi.start();
    
    return 0 ;
}