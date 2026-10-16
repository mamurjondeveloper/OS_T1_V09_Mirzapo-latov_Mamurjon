#include <stdio.h>
#include <stdlib.h>

signed main(){
    char s[1000];
    scanf("%[^\n]",s);
    char **a=malloc(100*sizeof(char*));
    int count=0,i=0;
    while(s[i]!='\0'){
        while(s[i]==' '||s[i]=='\t')
            i++;
        if(s[i]=='\0')
            break;
        int start=i;
        while(s[i]!=' '&&s[i]!='\t'&&s[i]!='\0')
            i++;
        int len=i-start;
        a[count]=malloc((len+1)*sizeof(char));
        for(int j=0;j<len;j++)
            a[count][j]=s[start+j];
        a[count][len]='\0';
        count++;
    }
    for(int i=0;i<count;i++)
        printf("%s\n",a[i]);
    for(int i=0;i<count;i++)
        free(a[i]);
    free(a);
    return 0;
}
