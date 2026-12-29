/********************************************************************
 *                                                                  *
 * THIS FILE IS PART OF THE OggVorbis SOFTWARE CODEC SOURCE CODE.   *
 * USE, DISTRIBUTION AND REPRODUCTION OF THIS LIBRARY SOURCE IS     *
 * GOVERNED BY A BSD-STYLE SOURCE LICENSE INCLUDED WITH THIS SOURCE *
 * IN 'COPYING'. PLEASE READ THESE TERMS BEFORE DISTRIBUTING.       *
 *                                                                  *
 * THE OggVorbis SOURCE CODE IS (C) COPYRIGHT 1994-2001             *
 * by the XIPHOPHORUS Company http://www.xiph.org/                  *
 *                                                                  *
 ********************************************************************

 function: residue backend 0 partitioner/classifier
 last mod: $Id: residuesplit.c,v 1.13 2001/12/20 01:00:40 segher Exp $

 ********************************************************************/

#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdio.h>
#include <limits.h>
#include <errno.h>
#include "bookutil.h"

/* does not guard against invalid settings; eg, a subn of 16 and a
   subgroup request of 32.  Max subn of 128 */
static float _testhack(float *vec,int n){
  int i,j=0;
  float max=0.f;
  float temp[128];
  float entropy=0.;

  /* setup */
  for(i=0;i<n;i++)temp[i]=fabs(vec[i]);

  /* handle case subgrp==1 outside */
  for(i=0;i<n;i++)
    if(temp[i]>max)max=temp[i];

  for(i=0;i<n;i++)temp[i]=rint(temp[i]);

  for(i=0;i<n;i++)
    entropy+=temp[i];
  return entropy;

  /*while(1){
    entropy[j]=max;
    n>>=1;
    j++;

    if(n<=0)break;
    for(i=0;i<n;i++){
      temp[i]+=temp[i+n];
    }
    max=0.f;
    for(i=0;i<n;i++)
      if(temp[i]>max)max=temp[i];
      }*/
}

static FILE *of;
static FILE **or;

/* we evaluate the the entropy measure for each interleaved subgroup */
/* This is currently a bit specific to/hardwired for mapping 0; things
   will need to change in the future when we get real multichannel
   mappings */
int quantaux(float *res,int n,float *ebound,float *mbound,int *subgrp,int parts, int subn, 
	     int *class){
  long i,j,part=0;
  int aux;

  for(i=0;i<=n-subn;i+=subn,part++){
    float max=0.f;
    float lentropy=0.f;

    lentropy=_testhack(res+i,subn);

    for(j=0;j<subn;j++)
      if(fabs(res[i+j])>max)max=fabs(res[i+j]);

    for(j=0;j<parts-1;j++)
      if(lentropy<=ebound[j] &&
	 max<=mbound[j] &&
	 part<subgrp[j])
	break;
    class[part]=aux=j;
    
    fprintf(of,"%d, ",aux);
  }    
  fprintf(of,"\n");
  return(0);
}

int quantwrite(float *res,int n,int subn, int *class,int offset){
  long i,j,part=0;
  int aux;

  for(i=0;i<=n-subn;i+=subn,part++){
    aux=class[part];
    
    for(j=0;j<subn;j++)
      fprintf(or[aux+offset],"%g, ",res[j+i]);
    
    fprintf(or[aux+offset],"\n");
  }

  return(0);
}

static int getline(FILE *in,float *vec,int begin,int n){
  int i,next=0;

  reset_next_value();
  if(get_next_value(in,vec))return(0);
  if(begin){
    for(i=1;i<begin;i++)
      get_line_value(in,vec);
    next=0;
  }else{
    next=1;
  }

  for(i=next;i<n;i++)
    if(get_line_value(in,vec+i)){
      fprintf(stderr,"ran out of columns in input data\n");
      exit(1);
    }
  
  return(1);
}

static void usage(){
  fprintf(stderr,
	  "usage:\n" 
	  "residuesplit <res> [<res>] <begin,n,group> <baseout> <ent,peak,sub> [<ent,peak,sub>]...\n"
	  "   where begin,n,group is first scalar, \n"
	  "                          number of scalars of each in line,\n"
	  "                          number of scalars in a group\n"
	  "         ent is the maximum entropy value allowed for membership in a group\n"
	  "         peak is the maximum amplitude value allowed for membership in a group\n"
	  "         subn is the maximum subpartiton number allowed in the group\n\n");
  exit(1);
}

int main(int argc, char *argv[]){
  char *buffer;
  char *base;
  int i,j,parts,begin,n,subn,*subgrp,*class;
  FILE **res;
  int resfiles=0;
  int groups;
  float *ebound,*mbound,*vec;
  long c=0;
  if(argc<5)usage();

  /* Count only existing arguments with a complete .vqd suffix. */
  while(resfiles+1<argc){
    size_t input_length=strlen(argv[resfiles+1]);
    if(input_length<4 ||
       strcmp(argv[resfiles+1]+input_length-4,".vqd"))
      break;
    resfiles++;
  }
  if(resfiles<1 || argc-resfiles<4)usage();

  if(resfiles<=0 || (size_t)resfiles>(size_t)-1/sizeof(*res)){
    fprintf(stderr,"Too many residue input files\n");
    exit(1);
  }
  res=malloc(sizeof(*res)*(size_t)resfiles);
  if(!res){
    fprintf(stderr,"Out of memory allocating residue input list\n");
    exit(1);
  }
  for(i=0;i<resfiles;i++){
    res[i]=fopen(argv[i+1],"r");
    if(!res[i]){
      fprintf(stderr,"Could not open file %s\n",argv[1+i]);
      exit(1);
    }
  }

  base=strdup(argv[2+resfiles]);
  if(!base){
    fprintf(stderr,"Out of memory allocating output base name\n");
    exit(1);
  }
  {
    size_t base_length=strlen(base);
    if(base_length>(size_t)-1-20){
      fprintf(stderr,"Output base name is too long\n");
      exit(1);
    }
    buffer=malloc(base_length+20);
    if(!buffer){
      fprintf(stderr,"Out of memory allocating output filename\n");
      exit(1);
    }
  }
  {
    char *setting=argv[1+resfiles];
    char *end;
    long parsed_begin,parsed_n,parsed_subn;

    errno=0;
    parsed_begin=strtol(setting,&end,10);
    if(errno || end==setting || *end!=',')
      usage();
    setting=end+1;
    errno=0;
    parsed_n=strtol(setting,&end,10);
    if(errno || end==setting || *end!=',')
      usage();
    setting=end+1;
    errno=0;
    parsed_subn=strtol(setting,&end,10);
    if(errno || end==setting || *end!='\0' ||
       parsed_begin<0 || parsed_begin>INT_MAX ||
       parsed_n<=0 || parsed_n>INT_MAX ||
       parsed_subn<=0 || parsed_subn>128 || parsed_subn>parsed_n){
      fprintf(stderr,"Invalid begin, length, or group setting\n");
      exit(1);
    }
    begin=(int)parsed_begin;
    n=(int)parsed_n;
    subn=(int)parsed_subn;
    if(n%subn){
      fprintf(stderr,"n must be divisible by group\n");
      exit(1);
    }
    groups=n/subn;
  }

  /* how many parts?... */
  parts=argc-resfiles-2;
  if(parts<=0 || resfiles<=0 || parts>INT_MAX/resfiles ||
     (size_t)parts>(size_t)-1/sizeof(*ebound) ||
     (size_t)parts>(size_t)-1/sizeof(*mbound) ||
     (size_t)parts>(size_t)-1/sizeof(*subgrp) ||
     (size_t)parts>(size_t)-1/(size_t)resfiles ||
     (size_t)parts*(size_t)resfiles>(size_t)-1/sizeof(*or)){
    fprintf(stderr,"Invalid or oversized residue partition count\n");
    exit(1);
  }
  
  ebound=_ogg_malloc(sizeof(*ebound)*(size_t)parts);
  mbound=_ogg_malloc(sizeof(*mbound)*(size_t)parts);
  subgrp=_ogg_malloc(sizeof(*subgrp)*(size_t)parts);
  if(!ebound || !mbound || !subgrp){
    fprintf(stderr,"Out of memory allocating residue partition bounds\n");
    exit(1);
  }
  
  for(i=0;i<parts-1;i++){
    char *pos=strchr(argv[3+i+resfiles],',');
    subgrp[i]=0;
    if(*argv[3+i+resfiles]==',')
      ebound[i]=1e50f;
    else
      ebound[i]=atof(argv[3+i+resfiles]);

    if(!pos){
      mbound[i]=1e50f;
    }else{
      if(*(pos+1)==',')
	mbound[i]=1e50f;
      else
	mbound[i]=atof(pos+1);
      pos=strchr(pos+1,',');
      
       if(pos && *(pos+1)){
         char *end;
         long parsed_subgroup;
         errno=0;
         parsed_subgroup=strtol(pos+1,&end,10);
         if(errno || end==pos+1 || *end!='\0' ||
            parsed_subgroup<INT_MIN || parsed_subgroup>INT_MAX){
           fprintf(stderr,"Invalid subgroup limit in partition setting\n");
           exit(1);
         }
         subgrp[i]=(int)parsed_subgroup;
       }
       
    }
    if(subgrp[i]<=0)subgrp[i]=99999;
  }

  ebound[i]=1e50f;
  mbound[i]=1e50f;
  subgrp[i]=9999999;

  or=malloc((size_t)parts*(size_t)resfiles*sizeof(*or));
  if(!or){
    fprintf(stderr,"Out of memory allocating residue output list\n");
    exit(1);
  }
  sprintf(buffer,"%saux.vqd",base);
  of=fopen(buffer,"w");
  if(!of){
    fprintf(stderr,"Could not open file %s for writing\n",buffer);
    exit(1);
  }

  for(j=0;j<resfiles;j++){
    for(i=0;i<parts;i++){
      sprintf(buffer,"%s_%d%c.vqd",base,i,j+65);
      or[(size_t)i+(size_t)j*(size_t)parts]=fopen(buffer,"w");
      if(!or[(size_t)i+(size_t)j*(size_t)parts]){
	fprintf(stderr,"Could not open file %s for writing\n",buffer);
	exit(1);
      }
    }
  }
  
  if((size_t)n>(size_t)-1/sizeof(*vec) ||
     (size_t)groups>(size_t)-1/sizeof(*class)){
    fprintf(stderr,"Residue vector allocation size overflow\n");
    exit(1);
  }
  vec=_ogg_malloc(sizeof(*vec)*(size_t)n);
  class=_ogg_malloc(sizeof(*class)*(size_t)groups);
  if(!vec || !class){
    fprintf(stderr,"Out of memory allocating residue input buffers\n");
    exit(1);
  }
  /* get the input line by line and process it */
  while(1){
    if(getline(res[0],vec,begin,n)){
      quantaux(vec,n,ebound,mbound,subgrp,parts,subn,class);
      quantwrite(vec,n,subn,class,0);

      for(i=1;i<resfiles;i++){
	if(getline(res[i],vec,begin,n)){
	  quantwrite(vec,n,subn,class,parts*i);
	}else{
	  fprintf(stderr,"Getline loss of sync (%d).\n\n",i);
	  exit(1);
	}
      }
    }else{
      if(feof(res[0]))break;
      fprintf(stderr,"Getline loss of sync (0).\n\n");
      exit(1);
    }
    
    c++;
    if(!(c&0xf)){
      spinnit("kB so far...",(int)(ftell(res[0])/1024));
    }
  }
  for(i=0;i<resfiles;i++)
    fclose(res[i]);
  fclose(of);
  {
    size_t output_count=(size_t)parts*(size_t)resfiles;
    size_t output_index;
    for(output_index=0;output_index<output_count;output_index++)
      fclose(or[output_index]);
  }
  fprintf(stderr,"\rDone                         \n");
  _ogg_free(vec);
  _ogg_free(class);
  _ogg_free(ebound);
  _ogg_free(mbound);
  _ogg_free(subgrp);
  free(or);
  free(res);
  free(buffer);
  free(base);
  return(0);
}




