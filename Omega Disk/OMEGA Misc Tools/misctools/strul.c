/*********************************************

  Character table printer for upper half of
  charset..

*********************************************/

void main()
{
 unsigned char i;
 for (i=128;i<255;i++)
  printf("%d:\t%c\n",i,i);
}
