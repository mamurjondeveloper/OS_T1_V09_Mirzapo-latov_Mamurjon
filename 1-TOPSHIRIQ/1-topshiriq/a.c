#include <stdio.h>
#include <stdlib.h>

signed main(){
    int n,m,k;
    scanf("%d%d%d",&n,&m,&k);
    int *a=malloc(n*m*sizeof(int));
    int *b=malloc(m*k*sizeof(int));
    int *c=calloc(n*k,sizeof(int));
    for(int i=0;i<n*m;i++)
        scanf("%d",&a[i]);
    for(int i=0;i<m*k;i++)
        scanf("%d",&b[i]);
    for(int i=0;i<n;i++)
        for(int j=0;j<k;j++)
            for(int t=0;t<m;t++)
                c[i*k+j]+=a[i*m+t]*b[t*k+j];
    for(int i=0;i<n;i++){
        for(int j=0;j<k;j++)
            printf("%d ",c[i*k+j]);
        printf("\n");
    }
    free(a);
    free(b);
    free(c);
    return 0;
}