#include <string.h>
#include "../engine/db.h"
#include "../engine/variant.h"
#include "bench.h"
#include <pthread.h> //edw

#define DATAS ("testdb")
void _write_test(long int count, int r)
{
	int i;
	double cost;
	long long start,end;
	Variant sk, sv;
	DB* db;

	char key[KSIZE + 1];
	char val[VSIZE + 1];
	char sbuf[1024];

	memset(key, 0, KSIZE + 1);
	memset(val, 0, VSIZE + 1);
	memset(sbuf, 0, 1024);

	db = db_open(DATAS);

	start = get_ustime_sec();
	for (i = 0; i < count; i++) {
		if (r)
			_random_key(key, KSIZE);
		else
			snprintf(key, KSIZE, "key-%d", i);
		fprintf(stderr, "%d adding %s\n", i, key);
		snprintf(val, VSIZE, "val-%d", i);

		sk.length = KSIZE;
		sk.mem = key;
		sv.length = VSIZE;
		sv.mem = val;

		db_add(db, &sk, &sv);
		if ((i % 10000) == 0) {
			fprintf(stderr,"random write finished %d ops%30s\r", 
					i, 
					"");

			fflush(stderr);
		}
	}

	db_close(db);

	end = get_ustime_sec();
	cost = end -start;

	printf(LINE);
	printf("|Random-Write	(done:%ld): %.6f sec/op; %.1f writes/sec(estimated); cost:%.3f(sec);\n"
		,count, (double)(cost / count)
		,(double)(count / cost)
		,cost);	
}

void _read_test(long int count, int r)
{
	int i;
	int ret;
	int found = 0;
	double cost;
	long long start,end;
	Variant sk;
	Variant sv;
	DB* db;
	char key[KSIZE + 1];

	db = db_open(DATAS);
	start = get_ustime_sec();
	for (i = 0; i < count; i++) {
		memset(key, 0, KSIZE + 1);

		/* if you want to test random write, use the following */
		if (r)
			_random_key(key, KSIZE);
		else
			snprintf(key, KSIZE, "key-%d", i);
		fprintf(stderr, "%d searching %s\n", i, key);
		sk.length = KSIZE;
		sk.mem = key;
		ret = db_get(db, &sk, &sv);
		if (ret) {
			//db_free_data(sv.mem);
			found++;
		} else {
			INFO("not found key#%s", 
					sk.mem);
    	}

		if ((i % 10000) == 0) {
			fprintf(stderr,"random read finished %d ops%30s\r", 
					i, 
					"");

			fflush(stderr);
		}
	}

	db_close(db);

	end = get_ustime_sec();
	cost = end - start;
	printf(LINE);
	printf("|Random-Read	(done:%ld, found:%d): %.6f sec/op; %.1f reads /sec(estimated); cost:%.3f(sec)\n",
		count, found,
		(double)(cost / count),
		(double)(count / cost),
		cost);
}

typedef struct{
	DB* db;
	int thread_id;
	long int count;
	int read_percent;
	int r;
} ThreadArg;

void* thread_worker(void* arg){
	ThreadArg* targ = (ThreadArg*)arg;
	int i;
	
	char key[KSIZE+1];
	char val[VSIZE+1];

	unsigned int seed = time(NULL)^targ->thread_id;
	
	int reads = 0, writes = 0, found = 0;
	for(i = 0;i<targ->count;i++){
		Variant sk, sv; //se ka8e epanalipsi dhmiourgoume olokainourgies metablhtes
		memset(&sk,0,sizeof(Variant));		
		memset(&sv,0,sizeof(Variant));
		memset(key,0,KSIZE+1);
		memset(val,0,VSIZE+1);

		if(targ->r){
			_random_key(key,KSIZE);
		}else{
			snprintf(key,KSIZE,"key-%d",rand_r(&seed) % 100000);
		}
		sk.length = KSIZE;
		sk.mem = key;
		
		if((rand_r(&seed)%100) < targ->read_percent){

			reads++;
			if(db_get(targ->db,&sk,&sv) == 1){
				found++;
				if(sv.mem != NULL){
					free(sv.mem);			
				}
			}
		}else{
			writes++;
			snprintf(val,VSIZE,"val-%d",rand_r(&seed) % 100000);
			sv.length = VSIZE;
			sv.mem = val;
			db_add(targ->db,&sk,&sv);
		}
	}

	printf("Thread %d finished: %d reads (%d found), %d writes.\n", targ->thread_id,reads,found,writes);
	pthread_exit(NULL);
}

void _concurrent_test(long int count, int num_threads, int read_percent, int r){
	pthread_t threads[num_threads];
	ThreadArg args[num_threads];
	long int ops_per_thread = count / num_threads;
	long long start, end;
	double cost;
	DB* db;

	db = db_open(DATAS);
	start = get_ustime_sec();

	for(int i = 0; i < num_threads; i++){
		args[i].db = db;
		args[i].thread_id = i;
		args[i].count = ops_per_thread;
		args[i].read_percent = read_percent;
		args[i].r = r;
		pthread_create(&threads[i],NULL,thread_worker,(void*)&args[i]);
	}

	for(int i = 0; i < num_threads; i++){
		pthread_join(threads[i],NULL);
	}

	end = get_ustime_sec();
	cost = end - start;

	db_close(db);

	printf(LINE);
	printf("Concurrent-Test (threads:%d, read_ratio:%d%%, done:%ld): %6f sec/op; %.1f ops/sec; cost:%.3f(sec)\n",num_threads,read_percent,count,(double)(cost/count),(double)(count/cost),cost);
}