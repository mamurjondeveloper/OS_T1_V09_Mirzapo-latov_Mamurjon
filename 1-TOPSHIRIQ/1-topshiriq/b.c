#include <stdio.h>

#define MAX 100
void mul(const int *a,const int *b,int *c,int n,int m,int k){
    for(int i=0;i<n;i++)
        for(int j=0;j<k;j++)
            for(int t=0;t<m;t++)
                c[i*k+j]+=a[i*m+t]*b[t*k+j];
}

signed main(){
    int n,m,k;
    int a[MAX*MAX],b[MAX*MAX],c[MAX*MAX]={0};
    scanf("%d%d%d",&n,&m,&k);
    for(int i=0;i<n*m;i++)
        scanf("%d",&a[i]);
    for(int i=0;i<m*k;i++)
        scanf("%d",&b[i]);
    mul(a,b,c,n,m,k);
    for(int i=0;i<n;i++){
        for(int j=0;j<k;j++)
            printf("%d ",c[i*k+j]);
        printf("\n");
    }
    return 0;
}