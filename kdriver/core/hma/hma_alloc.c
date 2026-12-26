
/**
 * \mainpage Hardware Memory Allocator
 *
 * HMA는 Hardware(Hyunwoo?) Memory Allocator의 약자로 gfx, jpeg decoder,
 * video decoder, display engine 등 hardware element가 사용하는 메모리를
 * 관리하는 기능을 갓는 모듈이다. 이 메모리 할당자는 CMA(<a
 * href="http://lwn.net/Articles/461849/">Contiguous Memory Allocator</a>)의
 * 초기 버전을 많이 참고하였다.
 *
 * GP4에서 gfx, jpeg decoder 등 각각의 hardware element는 고정된 위치의
 * 메모리를 갓고 있는데, jpeg 그림을 decoding하거나 decoding된 그림을 display
 * engine으로 출력할 때 그 상황에 맞는 크기의 하드웨어 메모리가 필요하며,
 * 필요한 메모리 갯수 또한 상황에 따라 달라진다.
 *
 * 예를들어 jpeg decoding의 경우 decoding된 그림을 저장하는 메모리를 항상
 * 고정된 위치의 메모리 주소로 사용하고 있는데, 이는 web browser, MJPEG video
 * play 등 다중 프로세서에서 동시에 jpeg decoder로 접근할 때 decoded memory의
 * 일관성이 깨지는 문제가 생길 수 있다. 또한, 현재 gfx에 구현된 graphic
 * surface용 hardware memory allocator의 경우 alloc 후 free를 하지 않고
 * 프로세서를 끝내면 메모리 누수가 생기는 문제를 갓고 있어 이에 대한 보안도
 * 필요하다.
 *
 * 이러한 문제를 해결하기 위해 hardware memory를 관리하는 간단한 모듈을 만들어
 * 사용하고자 한다.  항상 동작하지 않는 hardware에 고정으로 할당된 memory 또한
 * 동적 할당을 할 수 있을 것으로 기대하며, 이런 경우 현재 부족한 메모리 자원을
 * 효과적으로 사용할 수 있을 것으로 기대한다.
 *
 *
 * \section structural 구성 및 구현 내용
 *
 * \subsection memorypool memory pool
 *
 * hardware module은 특정 영역의 메모리만을 접근할 수 있는 제약을 갓고 있기도
 * 하다. 예를 들어 display engine의 경우 첫번째 hardware memory bank(?)를 주로
 * 접근할 수 있다. 또한, memory allocator에서 사용할 수 있는 memory 공간이
 * 연속적이지 않고 몇군데로 나누어져 있을 수 있다. 이러한 경우를 고려해 메모리
 * 영역의 특성과 사용가능한 메모리 공간을 적당한 구역으로 나누어 memory pool로
 * 구분하였다.
 *
 * memory pool은 커다란 memory 덩어리로써, hma_pool_register_type() 함수를
 * 이용해 새로운 memory pool 을 등록하며, memory allocator가 메모리를 할당할 수
 * 있는 영역이 된다.  즉, 메모리를 할당하고자 하는 수요자는 자기가 메모리를
 * 할당하고자 하는 memory pool을 미리 알고 있어야 한다.
 *
 * memory pool은 한개만 있을 수도 있지만, 두개 이상이 존재할 수도 있다. 당연히
 * memory pool이 없다면 memory allocator가 동작할 수 없으며, memory allocator는
 * memory pool에서 적당히 빈 공간을 찾아 메모리를 할당해 준다.
 *
 *
 * \subsubsection memorypooltype memory pool type
 *
 * HMA pool 은 일반적인 HMA_POOL 과 CMA_POOL 가지 type 을 가질 수 있다.
 * CMA_POOL 의 경우 linux kernel 의 CMA 와 결합하여 HMA 가 사용하지 않는 메모리
 * 영역의 경우 linux kernel 이 사용할 수 있도록 해준다.
 *
 *
 * \subsubsection memorypoolalias memory pool alias
 *
 * memory pool 은 플랫폼, 칩 버전 등에 따라 다양한 모양으로 설정이 달라진다.
 * 이러한 설정을 편하게 하기 위해 hma_pool_alias() 함수를 이용해 memory pool 에
 * 별명을 부여할 수 있도록 한다.
 *
 * 예를들어 h15 chipset 에서는 GFX 가 사용하는 "surface" pool, VDEC 이 사용하는
 * "dpb" pool 이 각각 별도의 메모리 영역을 갖고 있다고 하자, 하지만 m16 chipset
 * 에서는 VDEC 이 사용하는 "dpb" pool 이 "surface" pool 과 함께 사용하도록 하고
 * 싶다면 "surface" pool 에 "dpb" 별명을 할당하면 m16 chipset 에서 "dpb" pool
 * 으로의 메모리 할당 요청은 모두 "surface" pool 에서 이루어질 것이다.
 *
 * 하나의 memory pool 은 하나 이상의 별명을 가질 수 있으며, /proc/hma 디렉토리
 * 아래에서 symbolic link 로 표현된다. 이러한 별명에 대한 설정은 각 모듈의
 * 초기화 과정에서 대부분 이루어진다.
 *
 *
 * \subsubsection memorypoolalias memory pool fallback
 *
 * memory pool 에서 memory allocator 가 메모리 할당을 하다가 더이상의 빈 자리가
 * 없어 메모리 할당을 실패하는 경우가 있다. 이런 경우 여유가 있는 다른 memory
 * pool 에서 다시 메모리 할당을 시도하게 할 수 있는데, 이런 경우
 * hma_pool_fallback() 함수를 사용해 fallback pool 을 설정하면 된다.
 *
 * 특정 memory pool 에 fallback pool 이 설정된 경우 해당 pool 에서 메모리
 * 할당이 실패한 경우 fallback pool 에서 다시 메모리 할당을 시도한다. 만약 다시
 * 시도하는 memory pool 에 대해 또다른 fallback pool 이 설정 된 경우 실패 했을
 * 때 fallback pool 을 다시한번 시도하게 된다.
 *
 * 만약 fallback pool 의 설정이 두개 이상의 memory pool 사이에서 원형을
 * 그리면서 반복하게 설정되어있으며, 모든 메모리가 없어 메모리 할당이 안되는
 * 상황에서 무한 루프로 빠져버릴 수 있다.
 *
 *
 * \subsubsection memorypooldisable memory pool disable
 *
 * memory pool 을 특정 시나리오에서 사용하지 않게 하고싶은 경우가 있다. 이런
 * 경우 hma_pool_disable() 함수를 이용해 일시적으로 비 활성화하거나 활성화 할
 * 수 있다.
 *
 * 비 활성화 된 memory pool 에서는 더이상 메모리 할당이 되지 않으며, 만약
 * fallback pool 이 설정된 경우 fallback pool 에서 메모리 할당을 시도한다.
 *
 * memory pool 을 disable 할 때 memory pool 에 이미 할당된 chunk 대해서 어떤
 * 동작도 하지 않으며, disable 이 설정 된 상태에서도 이전 할당된 memory chunk
 * 에 대해서는 free 가 가능하다.
 *
 *
 * \subsection memoryallocator memory allocator
 *
 * memory allocator는 주어진 memory pool에서 요청된 크기의 메모리를 요청된
 * address align에 맞도록 메모리를 할당한다. 보통 하드웨어 메모리의 경우 빈번히
 * 할당/해제가 되지 않고, 모듈의 시작지점에서 필요한 memory를 할당하고 모듈의
 * 동작이 끝나면 할당된 memory를 해제하므로 그렇게 고성능의 allocation
 * algorithm이 필요하지 않다. 또한, 하드웨어에 따라 요구하는 address align이
 * 다르므로 allocation algorithm을 최적화 시키기가 힘들다. 이러한 이유 때문에,
 * HMA에서 구현된 memory allocaton의 동작은 최대한 간단하게 했으며, 수행 성능은
 * 특별히 고려하지 않았다.
 *
 * memory allocator는 chunk 를 최소 단위로 해 linked list로 관리한다.  chunk 는
 * 메모리의 주소, 크기, 현재 할당 되어 사용중인지, 할당한 프로세스 이름은
 * 무엇인지 등의 정보를 갓고 있다. chunk 의 linked list는 pool 에 속해 있으며,
 * pool 은 memory pool의 이름, 시작주소, 크기, chunk 를 접근할 때 사용하는
 * lock, chunk 의 root list head 등을 갓고 있다.
 *
 *
 * \subsection procinterface /proc interface
 *
 * /proc 는 kernel 에서 제공하는 파일 시스템으로, 커널 내부의 드라이버나 각종
 * 정보를 사용자에게 전달해주는 파일 시스템이다. HMA의 memory allocator는 내부
 * 상태, 메모리의 사용 정보, 할당 정보, 등의 모든 정보를 /proc/hma 디렉토리
 * 아래에 있는 파일들로 사용자에게 전달한다. 또한 할당된 메모리 내용을 dump
 * 할수 있도록 하는 기능또한 지원한다.
 *
 * memory allocator에서 사용하는 각각의 pool 은 /proc/hma 디렉토리 아래에서
 * 하나의 디렉토리로 나타나며, 디렉토리 이름은 그 pool의 이름이다. 그 디렉토리
 * 안의 status 파일의 내용은 그 pool 에서 할당된 메모리 상태를 나타낸다.
 *
 * enable_dump 모듈 파라미터가 0이 아닌 값을 가질 때에는 hma_alloc() 함수
 * 등에서 할당하는 메모리에 대해 /proc/hma/pool_name/ 디렉토리 아래에 메모리
 * 덤프 용도로 할당 된 시작 주소에 해당하는 파일 이름을 생성한다. 이 파일을
 * 읽음으로써 할당된 memory chunk 의 내용을 읽을 수 있으며, dd, cat 프로그램을
 * 이용해 해당 메모리 내용을 dump 할수 있다.
 *
 * \subsection hma_driver user level interface
 *
 * memory allocator는 hma_alloc_user(), hma_alloc(), hma_free() 등 메모리를
 * 할당하고 반납하는 두개의 함수를 하드웨어 메모리가 필요한 드라이버에게
 * 제공한다.  하지만, 이는 커널 내부 함수로써, 드라이버 등 커널 레벨 함수이기
 * 때문에, 사용자 어플리케이션에서 바로 사용할 수 없다. 사용자
 * 어플리케이션에서도 이러한 하드웨어 메모리를 사용할 일이 있는데, 이때
 * hma_alloc(), hma_free() 함수를 제공하기 위해 character device driver를
 * 만들었다.
 *
 * 여기서 제공하는 character device driver는 하나의 file descriptor에서 하나의
 * chunk 를 할당할 수 있다. 사용자 어플리케이션에서 여러개의 메모리
 * 할당을 원한다면, 각각의 메모리 할당을 할때마다 여기서 제공하는 character
 * device driver를 open 해야 할 것이다.
 *
 * 사용자 어플리케이션에서 하나의 메모리를 할당하기 위해서는 먼저 device
 * driver를 open 한 다음 ioctl을 통해 사용하고자 하는 pool 이름과
 * 할당하는 메모리 크기, 메모리 시작주소의 alignment 값을 \ref hma_ioctl_alloc
 * 구조체를 통해 전달하면 된다. 사용한 메모리를 반납하기 위해 device driver를
 * close 하면 된다.
 *
 *
 * \subsection hma_library user level library
 *
 * \ref hma_driver 의 경우 device driver를 통해 open, ioctl, close system call
 * 함수를 호출해야 하므로 사용하기가 번거롭다. 사용자 라이브러리에서 이를
 * 사용하기 쉽게 하기 위해 \ref hma_driver 를 간단히 감싸는 라이브러리를 제공한다.
 *
 * 사용자 어플리케이션에서 메모리를 할당하기 위해서는 libhma_alloc() 함수를
 * 이용해 메모리를 할당한다. 할당한 메모리를 반납하기 위해서는 libhma_free()
 * 함수를 이용한다.
 *
 * 만약 사용자 어플리케이션을 끝내기 전에 할당한 메모리를 반납하는 경우라면,
 * libhma_free 함수는 호출할 필요가 없다. 할당한 메모리를 그대로 둔 채 사용자
 * 프로그램을 끝내면(exit() 함수를 호출 하거나 main()함수를 끝내버리면) 리눅스
 * 커널에서 현재 open 된 파일을 자동으로 close 해주기 때문에 \ref hma_driver
 * 드라이버에서 자동으로 hma_free() 함수를 호출 해 줄 것이다.
 *
 *
 * \section reference 참고 링크
 *  -# <a href="https://www.linux.com/learn/linux-career-center/37985-the-kernel-newbie-corner-kernel-debugging-using-proc-qsequenceq-files-part-1">kernel debugging using proc "sequence" files</a>
 *  -# <a href="http://lwn.net/Articles/461849/">contiguous memory allocator</a>
 *
 */

/**
 * \defgroup hma HMA
 *
 * hardware memory를 관리하는 핵심 모듈이다. hma_pool_register(),
 * hma_pool_unregister() 등의 함수로 memory pool을 관리하며, hma_alloc_user(),
 * hma_alloc(), hma_free() 등의 함수로 특정 메모리 pool 안에서 원하는 크기의
 * 메메모리를 할당하고 반납한다.
 *
 * memory pool은 사용 가능한 빈 공간의 메모리 덩이를 말하며, HMA 모듈이
 * 동작하기 위해서는 하나 이상의 memory pool이 주어져야 한다. 각각의 memory
 * pool은 null byte를 포함해 HMA_POOL_LEN 크기의 이름을 가지며, 이 이름을
 * 이용해 hma_alloc_user(), hma_alloc(), hma_free() 에서 memory pool을 지정할
 * 수 있다.
 */

#include <asm/cacheflush.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/sched.h>
#include <linux/proc_fs.h>
#include <linux/fs.h>
#include <linux/seq_file.h>
#include <linux/spinlock.h>
#include <linux/atomic.h>
#include <linux/version.h>
#include <linux/mm.h>
#include <linux/vmalloc.h>
#include <linux/sort.h>
#include <linux/gfp.h>
#include <linux/kallsyms.h>

#include <asm/io.h>
#include <asm/uaccess.h>

#include "hma_alloc.h"

#define pdebug(p,fmt,args...)	do{ if (p->debug_level > 0) printk(KERN_DEBUG"%s.%d: %s, "fmt,__func__,__LINE__,p->name,##args); }while(0)
#define debug(fmt,args...)	do{ if (debug_level > 0) printk(KERN_DEBUG"%s.%d: "fmt,__func__,__LINE__,##args); }while(0)
#define info(fmt,args...)	printk(KERN_INFO"%s.%d: "fmt,__func__,__LINE__,##args)
#define error(fmt,args...)	printk(KERN_ERR"%s.%d: "fmt,__func__,__LINE__,##args)

static int debug_level;
module_param_named(debug_alloc, debug_level, int, 0640);

static int enable_dump;
module_param(enable_dump, int, 0644);

static int enable_profiling;
module_param(enable_profiling, int, 0644);

static int dump_status_on_no_memory = 1;
module_param(dump_status_on_no_memory, int, 0644);
MODULE_PARM_DESC(dump_status_on_no_memory,
		 "0: no print, "
		 "1: ignore repeated alloc failure, "
		 "2: print all alloc failure");

static int dump_stack_on_no_memory;
module_param(dump_stack_on_no_memory, int, 0644);

static int current_key;
module_param(current_key, int, 0400);

static int minimal_align = 1;
module_param(minimal_align, int, 0644);

#define KEY_HASH_SIZE	32
static struct list_head key_hash[KEY_HASH_SIZE];
static DEFINE_SPINLOCK(key_lock);

#if defined(CONFIG_CMA) && (LINUX_VERSION_CODE >= KERNEL_VERSION(3,16,7))
#define SUPPORT_CMA
#endif
struct hma_pool;
/*
 * 메모리 할당을 위해 나타내는 최소의 메모리 조각을 나타낸다.
 */
struct hma_chunk {
	struct list_head list;

	phys_addr_t addr;
	int size;

	struct hma_pool *pool;

	char *user;
	atomic_t users;
#ifdef SUPPORT_CMA
	atomic_t cma_users;
#endif

	/* for memory dump */
	char *dumpname;

	/* virtual address for proc memory dump */
	void *virt;

	unsigned int key;
	struct list_head hash;
};

/*
 * 메모리 영역을 나타낸다.
 *
 * hma_pool 은 hma_chunk을 포함하며, 메모리 영역을 나타낸다.
 */
struct hma_pool {
	/* pool informations */
	char name[HMA_POOL_LEN];
	phys_addr_t start;
	int size;
	char fallback[HMA_POOL_LEN];
	bool disabled;
	bool bigcma;

	/* memory chunk list */
	struct mutex lock;
	struct list_head using_list;
	struct list_head free_list;	/* always sorted by address */

	/* for procfs interface */
	struct proc_dir_entry *dir_entry;
	struct hma_chunk **chunks;
	int chunks_num;
	int peak;

	/* for time optimization */
#ifdef SUPPORT_CMA
	u64 cma_alloc_time, cma_alloc_maxtime;
	int cma_alloc_num;
#endif
	u64 alloc_time, alloc_maxtime;
	u64 free_time, free_maxtime;
	int alloc_num, free_num;

	struct list_head list;
	enum hma_pool_type type;

	int debug_level;
	bool last_failed;
};

static struct proc_dir_entry *hma_proc_entry;
static LIST_HEAD(pool_list);

struct hma_pool_alias {
	struct list_head list;
	char alias[HMA_POOL_LEN];	/* alias name */
	char name[HMA_POOL_LEN];	/* real pool name */

	/* original pool in case of alias */
	struct hma_pool *pool;
};
static LIST_HEAD(pool_alias_list);

static struct hma_pool *hma_pool_search(const char *poolname)
{
	struct list_head *now;

	list_for_each(now, &pool_alias_list) {
		struct hma_pool_alias *alias;
		alias = container_of(now, struct hma_pool_alias, list);

		if (!strcmp(alias->alias, poolname))
			return alias->pool;
	}

	list_for_each(now, &pool_list) {
		struct hma_pool *pool;
		pool = container_of(now, struct hma_pool, list);

		if (!strcmp(pool->name, poolname))
			return pool;
	}

	return NULL;
}

static struct hma_chunk *search_best_match(struct hma_pool *pool,
					   int size, int align,
					   phys_addr_t preferred)
{
	struct list_head *now;
	struct hma_chunk *best;
	int best_size;
	int free_sum;

	best = NULL;
	best_size = INT_MAX;
	free_sum = 0;

	list_for_each(now, &pool->free_list) {
		struct hma_chunk *this;

		this = container_of(now, struct hma_chunk, list);

		if (atomic_read(&this->users) == 0) {
			phys_addr_t aligned_addr;
			int free_size;

			if (preferred) {
				if (this->addr <= preferred &&
				    preferred <= this->addr + this->size) {
					best = this;
					break;
				}
			} else {
				free_sum += this->size;

				aligned_addr =
				    (this->addr + align - 1) & ~(align - 1);
				free_size =
				    this->size - (aligned_addr - this->addr);

				if (free_size >= size && best_size > free_size) {
					best = this;
					best_size = free_size;
				}
			}
		}
	}

	if (!preferred) {
		if (pool->size - free_sum > pool->peak)
			pool->peak = pool->size - free_sum;
	}

	return best;
}

static struct hma_chunk *new_chunk(phys_addr_t addr, int size)
{
	struct hma_chunk *chunk;

	chunk = kcalloc(1, sizeof(*chunk), GFP_KERNEL);
	if (chunk == NULL) {
		error("calloc failed\n");
		return NULL;
	}
	chunk->addr = addr;
	chunk->size = size;
	INIT_LIST_HEAD(&chunk->list);
	INIT_LIST_HEAD(&chunk->hash);

	return chunk;
}

/* user must lock "key_lock" before calling this */
static bool is_unique_key(unsigned int key)
{
	struct list_head *now;

	list_for_each(now, &key_hash[key % KEY_HASH_SIZE]) {
		struct hma_chunk *t;

		t = container_of(now, struct hma_chunk, hash);
		if (t->key == key)
			return false;
	}

	return true;
}

#ifdef SUPPORT_CMA
static DEFINE_MUTEX(cma_mutex);
static int _get_cma(struct hma_pool *pool, phys_addr_t addr, int size)
{
	int ret = 0;
	int retry = 1;
	u64 time_start = 0;

	if (unlikely(enable_profiling))
		time_start = local_clock();

	WARN(addr & (PAGE_SIZE - 1), "address is not aligned on PAGE. %pap\n",
	     &addr);

	mutex_lock(&cma_mutex);
	while (retry--) {
		ret = alloc_contig_range(__page_to_pfn(phys_to_page(addr)),
					 __page_to_pfn(phys_to_page(addr)) +
					 (size >> PAGE_SHIFT));
		if (ret < 0)
			error("alloc from CMA(%s) fail. %pap %x %d %d\n",
			      pool->name, &addr, size, ret, retry);
		else
			break;
	}
	if (ret < 0)
		error("failed to allocate CMA(%s). %pap, %d\n",
		      pool->name, &addr, size);
	else if (!PageHighMem(phys_to_page(addr)))
		/*
		 * Android used these pages until now, and the CPU cache can still hold what it wrote. Written out later, that would
		 * land on top of the decoder's pictures.
		 */
		__dma_flush_range(phys_to_virt(addr), phys_to_virt(addr) + size);
	mutex_unlock(&cma_mutex);

	if (unlikely(enable_profiling)) {
		time_start = local_clock() - time_start;

		pool->cma_alloc_time += time_start;
		pool->cma_alloc_num++;

		if (pool->cma_alloc_maxtime < time_start)
			pool->cma_alloc_maxtime = time_start;
	}

	return ret;
}

static int get_cma(struct hma_chunk *chunk)
{
	struct hma_pool *pool = chunk->pool;
	int ret = 0;
	int cma_count;

	cma_count = atomic_inc_return(&chunk->cma_users);
	if (cma_count > 1) {
		info("already cma allocated. %d\n", cma_count);
		return 0;
	}

	pdebug(pool, "alloc cma.. %d\n", chunk->size);
	ret = _get_cma(pool, chunk->addr, ALIGN(chunk->size, PAGE_SIZE));
	pdebug(pool, "alloc cma done.\n");

	if (ret < 0)
		atomic_dec(&chunk->cma_users);

	return ret;
}

static int _put_cma(struct hma_pool *pool, phys_addr_t addr, int size)
{
	mutex_lock(&cma_mutex);
	free_contig_range(__page_to_pfn(phys_to_page(addr)),
			  size >> PAGE_SHIFT);
	mutex_unlock(&cma_mutex);

	pdebug(pool, "free from CMA(%s) %pap %x\n", pool->name, &addr, size);

	return 0;
}

static int put_cma(struct hma_chunk *chunk)
{
	int ret;

	if (!atomic_dec_and_test(&chunk->cma_users))
		return 0;

	ret = _put_cma(chunk->pool, chunk->addr, ALIGN(chunk->size, PAGE_SIZE));

	return ret;
}
#else
static inline int get_cma(struct hma_chunk *chunk)
{
	return 0;
}

static inline int put_cma(struct hma_chunk *chunk)
{
	return 0;
}
#endif

static struct hma_chunk *_hma_alloc(struct hma_pool *pool,
				    int size, int align, phys_addr_t preferred,
				    const char *user)
{
	struct hma_chunk *best, *prev, *next;
	phys_addr_t addr;
	int size_before, size_after;
	u64 time_start = 0;

	if (pool->disabled) {
		pdebug(pool, "disabled.\n");
		return NULL;
	}
#ifdef SUPPORT_CMA
	if (pool->type == CMA_POOL && align < PAGE_SIZE) {
		pdebug(pool, "too small align for CMA. "
		       "change align 0x%x to 0x%lx\n", align, PAGE_SIZE);

		align = PAGE_SIZE;
	}
#endif

	if (align < minimal_align)
		align = minimal_align;

	if (!preferred && (align & (align - 1)) != 0) {
		error("wrong align value 0x%x\n", align);
		return NULL;
	}

	if (size <= 0) {
		error("no size\n");
		return NULL;
	}

	/* lock mutex */
	mutex_lock(&pool->lock);

	if (unlikely(enable_profiling))
		time_start = local_clock();

	prev = next = NULL;

	/* search the best matching free chunk */
	best = search_best_match(pool, size, align, preferred);
	if (best == NULL) {
		debug("no best match\n");
		goto nomem;
	}

	if (!preferred)
		addr = (best->addr + align - 1) & ~(align - 1);
	else
		addr = preferred;
	size_before = addr - best->addr;
	size_after = best->size - size_before - size;

	/* 찾은 메모리 덩어리에서 주소 align을 맞춘 앞쪽과 뒷쪽 메모리의 조각에
	 * 대한 메모리 조각을 다시 등록한다. */
	if (size_before > 0) {
		prev = new_chunk(best->addr, size_before);
		if (prev == NULL)
			goto nomem;
	}

	/* 뒷쪽 메모리 조각을 등록한다 */
	if (size_after > 0) {
		next = new_chunk(addr + size, size_after);
		if (next == NULL)
			goto nomem;
	}

	best->pool = pool;

#ifdef SUPPORT_CMA
	if (pool->type == CMA_POOL) {
		phys_addr_t org_addr;
		int org_size;

		/* get_cma() requires chunk->addr, chunk->size */
		org_addr = best->addr;
		org_size = best->size;
		best->addr = addr;
		best->size = size;
		if (get_cma(best) < 0) {
			best->addr = org_addr;
			best->size = org_size;
			goto nomem;
		}
	} else if (pool->type == BIGCMA_POOL && list_empty(&pool->using_list)) {
		if (_get_cma(pool, pool->start, pool->size) < 0)
			goto nomem;
		pool->bigcma = true;
	}
#endif

	if (prev)
		list_add_tail(&prev->list, &best->list);
	if (next)
		list_add(&next->list, &best->list);

	/* 메모리 조각의 주소와 크기를 사용자 요청 값으로 변경한다. */
	best->addr = addr;
	best->size = size;
	atomic_inc(&best->users);
	if (best->user) {
		kfree(best->user);
		best->user = NULL;
	}
	if (user)
		best->user = kstrdup(user, GFP_KERNEL);

	/* linked list를 갱신한다.
	 * best chunk를 free_list 에서 using_list로 옮긴다 */
	list_del(&best->list);
	list_add(&best->list, &pool->using_list);

	/* initialize key and hash list */
	INIT_LIST_HEAD(&best->hash);
	spin_lock(&key_lock);
	do {
		current_key++;

		/* zero means allocation failure. skip zero key */
		if (unlikely(current_key == 0))
			current_key++;
	}
	while (!is_unique_key(current_key));
	best->key = current_key;
	list_add(&best->hash, &key_hash[best->key % KEY_HASH_SIZE]);
	spin_unlock(&key_lock);

	if (unlikely(enable_profiling)) {
		time_start = local_clock() - time_start;

		pool->alloc_time += time_start;
		pool->alloc_num++;

		if (pool->alloc_maxtime < time_start)
			pool->alloc_maxtime = time_start;
	}

	pool->last_failed = false;
	mutex_unlock(&pool->lock);

	return best;

 nomem:
	if (prev)
		kfree(prev);
	if (next)
		kfree(next);

	if (pool->fallback[0] != 0) {
		printk("Fail to allc in %s, try fallback to %s\n", pool->name,
		       pool->fallback);
	} else if ((dump_status_on_no_memory == 1 && !pool->last_failed) ||
		   dump_status_on_no_memory > 1) {
		struct hma_chunk *chunk;
		struct list_head *now;

		printk("pool, %s, using list\n", pool->name);
		list_for_each(now, &pool->using_list) {
			chunk = container_of(now, struct hma_chunk, list);

			printk("%pap - %07x, %s\n",
			       &chunk->addr, chunk->size, chunk->user);
		}

		printk("pool, %s, free list\n", pool->name);
		list_for_each(now, &pool->free_list) {
			chunk = container_of(now, struct hma_chunk, list);

			printk("%pap - %07x, %s\n",
			       &chunk->addr, chunk->size, chunk->user);
		}

		printk("done.\n");
	}
	pool->last_failed = true;
	mutex_unlock(&pool->lock);
	return NULL;
}

static int dump_open(struct inode *inode, struct file *file)
{
	struct hma_chunk *chunk;

#if (LINUX_VERSION_CODE < KERNEL_VERSION(3,10,0))
	struct proc_dir_entry *dp;
	dp = PDE(inode);
	chunk = dp->data;

#else
	chunk = PDE_DATA(inode);
#endif
	debug("hma dump_open: %pap, %s\n",
	      &chunk->addr, chunk->user ? chunk->user : "<null>");

	file->private_data = chunk;
	chunk->virt = hma_map(chunk->addr, chunk->size);

	return 0;
}

static ssize_t dump_read(struct file *file, char __user * buf, size_t len,
			 loff_t * off)
{
	ssize_t read;
	long ret;
	struct hma_chunk *chunk = file->private_data;

	if (*off > chunk->size)
		return -EFAULT;

	if (*off + len >= chunk->size)
		len = chunk->size - *off;

	ret = copy_to_user(buf, chunk->virt + *off, len);
	read = len - ret;

	*off += read;
	return read;
}

static loff_t dump_llseek(struct file *file, loff_t off, int orig)
{
	struct hma_chunk *chunk = file->private_data;

	switch (orig) {
	case SEEK_CUR:
		off += file->f_pos;
	case SEEK_SET:
		if (off > chunk->size)
			return -EINVAL;

		file->f_pos = off;
		break;
	default:
		return -EINVAL;
	}

	return off;
}

static int dump_release(struct inode *inode, struct file *file)
{
	struct hma_chunk *chunk = file->private_data;

	hma_unmap(chunk->virt);
	chunk->virt = NULL;

	return 0;
}

static struct file_operations dump_fops = {
	.open = dump_open,
	.read = dump_read,
	.llseek = dump_llseek,
	.release = dump_release,
};

static unsigned int alloc(const char *poolname,
			  int size, int align,
			  phys_addr_t preferred, const char *user,
			  phys_addr_t * addr)
{
	struct hma_pool *pool;
	struct hma_chunk *chunk;

	debug("0x%08x(0x%08x) on %s by %s, preferred %pap\n",
	      size, align,
	      poolname == NULL ? "<null>" : poolname,
	      user == NULL ? "<null>" : user, &preferred);

	*addr = 0;

	if (poolname == NULL || *poolname == 0) {
		struct list_head *now;

		error("no pool provided. will not supported soon.\n");
		list_for_each(now, &pool_list) {
			pool = container_of(now, struct hma_pool, list);

			chunk = _hma_alloc(pool, size, align, preferred, user);
			if (chunk != NULL)
				goto allocated;
		}
	} else {
		const char *alloc_poolname;
		int fallback_count = 0;

		alloc_poolname = poolname;

 try_again:
		/* search memory pool */
		pool = hma_pool_search(alloc_poolname);
		if (pool == NULL) {
			error("no such a pool name. %s\n", alloc_poolname);
			return 0;
		}

		chunk = _hma_alloc(pool, size, align, preferred, user);
		if (chunk != NULL)
			goto allocated;

		if (pool->fallback[0]) {
			pdebug(pool, "try fallback, %s. count %d\n",
			       pool->fallback, fallback_count);
			debug
			    ("no memory in %s. try to fallback to %s. fallback count %d\n",
			     alloc_poolname, pool->fallback, fallback_count);

			alloc_poolname = pool->fallback;
			fallback_count++;
			goto try_again;
		} else if (!pool->last_failed)
			error("alloc failed on %s. fallback count %d\n",
			      alloc_poolname, fallback_count);
	}

	if (!pool->last_failed) {
		error("no memory for %s. "
		      "size:0x%x, align:0x%x, user:%s, pool:%s\n",
		      user ? user : "<null>",
		      size, align, user, poolname ? poolname : "<null>");
	}
	if (dump_stack_on_no_memory)
		dump_stack();

	return 0;

 allocated:
	if (enable_dump && pool->dir_entry) {
		chunk->dumpname = kmalloc(sizeof(phys_addr_t) * 2 + 1,
					  GFP_KERNEL);

		if (chunk->dumpname) {
			sprintf(chunk->dumpname, "%pap", &chunk->addr);
			proc_create_data(chunk->dumpname, 0440,
					 pool->dir_entry, &dump_fops, chunk);
		}
	}

	debug("allocated %pap\n", &chunk->addr);
	pdebug(pool, "%pap, 0x%08x(0x%08x) on %s by %s, preferred %pap\n",
	       &chunk->addr, size, align,
	       poolname == NULL ? "<null>" : poolname,
	       user == NULL ? "<null>" : user, &preferred);
	*addr = chunk->addr;
	return chunk->key;
}

/**
 * \ingroup hma
 * \brief 메모리 할당을 한다.
 *
 * \a poolname 에 해당하는 memory pool 이름에서 \a preferred 주소의 위치에서 \a
 * size 크기의 메모리를 할당한다.  hma_alloc_preferred() 함수와 같은 기능을 하나
 * 메모리 사용자 이름을 \a user 를 통해 정해줄 수 있다.
 *
 * 사용자 이름으로 정하는 \a user 는 디버깅 용도로 사용하게 된다. 사용자 이름을
 * 특별히 정하지 않으려면 hma_alloc() 함수를 사용할 수 있다.
 *
 * multithread에 안전하다.
 *
 * \param poolname	memory pool name
 * \param size		memory size
 * \param preferred	alloc address for specific area
 * \param user		memory user. used for debuging.
 */
phys_addr_t hma_alloc_preferred_user(const char *poolname,
				     int size, phys_addr_t preferred,
				     const char *user)
{
	phys_addr_t addr;

	alloc(poolname, size, 0, preferred, user, &addr);

	return addr;
}

EXPORT_SYMBOL(hma_alloc_preferred_user);

/**
 * \ingroup hma
 * \brief 메모리 할당을 한다.
 *
 * \a poolname 에 해당하는 memory pool 이름에서 \a preferred 주소의 위치에서 \a
 * size 크기의 메모리를 할당한다.
 *
 * multithread에 안전하다.
 *
 * \param poolname	memory pool name
 * \param size		memory size
 * \param align		memory align. ex. 0x1000 for 12bit aligned.
 */
phys_addr_t hma_alloc_preferred(const char *poolname,
				int size, phys_addr_t preferred)
{
	char comm[TASK_COMM_LEN + 1];
	phys_addr_t addr;

	__get_task_comm(comm, sizeof(comm), current);
	comm[TASK_COMM_LEN] = 0;

	alloc(poolname, size, 0, preferred, comm, &addr);

	return addr;
}

EXPORT_SYMBOL(hma_alloc_preferred);

/**
 * \ingroup hma
 * \brief 메모리 할당을 한다.
 *
 * \a poolname 에 해당하는 memory pool 이름에서 \a size 크기의 메모리를
 * 할당한다. 메모리의 시작주소는 \a align 에 align 시킨다. hma_alloc() 함수와
 * 같은 기능을 하나 메모리 사용자 이름을 \a user 를 통해 정해줄 수 있다.
 *
 * 사용자 이름으로 정하는 \a user 는 디버깅 용도로 사용하게 된다. 사용자 이름을
 * 특별히 정하지 않으려면 hma_alloc() 함수를 사용할 수 있다.
 *
 * multithread에 안전하다.
 *
 * \param poolname	memory pool name
 * \param size		memory size
 * \param align		memory align. 0x1000 for 12bit aligned.
 * \param user		memory user. used for debuging.
 */
phys_addr_t hma_alloc_user(const char *poolname,
			   int size, int align, const char *user)
{
	phys_addr_t addr;

	alloc(poolname, size, align, 0, user, &addr);

	return addr;
}

EXPORT_SYMBOL(hma_alloc_user);

/**
 * \ingroup hma
 * \brief 메모리를 할당한다.
 *
 * see hma_alloc_user()
 */
unsigned int hma_allock_user(const char *poolname,
			     int size, int align,
			     const char *user, phys_addr_t * addr)
{
	return alloc(poolname, size, align, 0, user, addr);
}

EXPORT_SYMBOL(hma_allock_user);

/**
 * \ingroup hma
 * \brief 메모리 할당을 한다.
 *
 * \a poolname에 해당하는 memory pool 이름에서 \a size 크기의 메모리를
 * 할당한다. 메모리의 시작주소는 \a align 에 align 시킨다.
 *
 * multithread에 안전하다.
 *
 * \param poolname	memory pool name
 * \param size		memory size
 * \param align		memory align. ex. 0x1000 for 12bit aligned.
 */
phys_addr_t hma_alloc(const char *poolname, int size, int align)
{
	char comm[TASK_COMM_LEN + 1];
	phys_addr_t addr;

	__get_task_comm(comm, sizeof(comm), current);
	comm[TASK_COMM_LEN] = 0;

	alloc(poolname, size, align, 0, comm, &addr);

	return addr;
}

EXPORT_SYMBOL(hma_alloc);

/**
 * \ingroup hma
 * \brief 메모리를 할당한다.
 *
 * see hma_alloc()
 */
unsigned int hma_allock(const char *poolname,
			int size, int align, phys_addr_t * addr)
{
	char comm[TASK_COMM_LEN + 1];

	__get_task_comm(comm, sizeof(comm), current);
	comm[TASK_COMM_LEN] = 0;

	return alloc(poolname, size, align, 0, comm, addr);
}

EXPORT_SYMBOL(hma_allock);

static struct hma_chunk *get_chunk_locked(struct hma_pool *pool,
					  struct hma_chunk *chunk)
{
	int c;

	c = atomic_inc_return(&chunk->users);
	if (c == 1) {
		struct hma_chunk *t;
		struct list_head *now, *pos;

		debug("%pap, move to using list\n", &chunk->addr);
		/* free_list 에서 using_list 로 옮긴다 */
		list_del(&chunk->list);

		pos = &pool->using_list;
		list_for_each(now, &pool->using_list) {
			t = container_of(now, struct hma_chunk, list);

			debug("check %pap..\n", &t->addr);
			if (chunk->addr < t->addr)
				break;

			pos = now;
		}
		list_add(&chunk->list, pos);
	}

	return chunk;
}

static void put_chunk_locked(struct hma_pool *pool, struct hma_chunk *chunk)
{
	struct hma_chunk *t, *prev, *next;
	struct list_head *now, *pos;

	if (!atomic_dec_and_test(&chunk->users))
		return;

	debug("free %pap, size %d\n", &chunk->addr, chunk->size);
	pdebug(pool, "free %pap, size %d\n", &chunk->addr, chunk->size);

	/* chunk 를 using_list 에서 free_list 로 옮긴다 */
	list_del(&chunk->list);

	pos = &pool->free_list;
	list_for_each(now, &pool->free_list) {
		t = container_of(now, struct hma_chunk, list);

		if (chunk->addr < t->addr)
			break;

		pos = now;
	}
	list_add(&chunk->list, pos);

	/* 이웃한 chunk 를 합친다 */
	prev = next = NULL;
	if (chunk->list.prev != &pool->free_list)
		prev = container_of(chunk->list.prev, struct hma_chunk, list);
	if (chunk->list.next != &pool->free_list)
		next = container_of(chunk->list.next, struct hma_chunk, list);

	if (prev != NULL && prev->addr + prev->size == chunk->addr) {
		debug("merge with previous one\n");
#ifdef SUPPORT_CMA
		{
			int c1, c2;

			c1 = atomic_read(&chunk->cma_users);
			c2 = atomic_read(&prev->cma_users);
			if (c1 != c2)
				error
				    ("Oops. cma user count is not same. %d != %d\n",
				     c1, c2);
		}
#endif

		prev->size += chunk->size;
		list_del(&chunk->list);

		if (chunk->user)
			kfree(chunk->user);

		kfree(chunk);

		chunk = prev;
	}

	if (next != NULL && chunk->addr + chunk->size == next->addr) {
		debug("merge with next one\n");
#ifdef SUPPORT_CMA
		{
			int c1, c2;

			c1 = atomic_read(&chunk->cma_users);
			c2 = atomic_read(&next->cma_users);
			if (c1 != c2)
				error
				    ("Oops. cma user count is not same. %d != %d\n",
				     c1, c2);
		}
#endif

		chunk->size += next->size;
		list_del(&next->list);

		if (next->user)
			kfree(next->user);

		kfree(next);
	}
#ifdef SUPPORT_CMA
	if (pool->type == BIGCMA_POOL &&
	    pool->bigcma && list_empty(&pool->using_list)) {
		_put_cma(pool, pool->start, pool->size);
		pool->bigcma = false;
	}
#endif
}

/* lock pool->lock by caller */
static int _hma_free_chunk(struct hma_chunk *chunk)
{
	struct hma_pool *pool = chunk->pool;
	chunk->key = 0;

	if (chunk->dumpname) {
		remove_proc_entry(chunk->dumpname, chunk->pool->dir_entry);

		kfree(chunk->dumpname);
	}
#ifdef SUPPORT_CMA
	if (pool->type == CMA_POOL)
		put_cma(chunk);
#endif

	put_chunk_locked(chunk->pool, chunk);

	return 0;
}

static int _hma_free(struct hma_pool *pool, phys_addr_t addr)
{
	struct hma_chunk *chunk;
	struct list_head *now;
	u64 time_start = 0;
	int doing_fallback = 0;

 do_fallback:
	mutex_lock(&pool->lock);

	if (unlikely(enable_profiling))
		time_start = local_clock();

	chunk = NULL;
	list_for_each(now, &pool->using_list) {
		struct hma_chunk *t;
		t = container_of(now, struct hma_chunk, list);

		if (t->addr == addr && atomic_read(&t->users) > 0) {
			chunk = t;
			break;
		}
	}
	if (chunk == NULL) {
		info("no such a chunk for addr %pap in %s\n",
		     &addr, pool->name);
		goto try_fallback;
	}
	WARN(chunk->pool != pool, "wrong pool???\n");
	spin_lock(&key_lock);
	list_del(&chunk->hash);
	spin_unlock(&key_lock);

	_hma_free_chunk(chunk);

	mutex_unlock(&pool->lock);

	if (unlikely(enable_profiling)) {
		time_start = local_clock() - time_start;

		pool->free_time += time_start;
		pool->free_num++;

		if (pool->free_maxtime < time_start)
			pool->free_maxtime = time_start;
	}

	return 0;

 try_fallback:
	mutex_unlock(&pool->lock);

	if (doing_fallback || !pool->fallback[0]) {
		error("no such a chunk for addr %pap in %s\n",
		      &addr, pool->name);
		return -1;
	}

	info("try to search in %s\n", pool->fallback);
	pool = hma_pool_search(pool->fallback);
	if (pool == NULL) {
		error("no such a pool name %s\n", pool->fallback);
		return -1;
	}

	doing_fallback = 1;
	goto do_fallback;
}

/**
 * \ingroup hma
 * \brief 사용 후 메모리를 반환한다.
 *
 * hma_alloc() 혹은 hma_alloc_user() 함수에 의해 할당받은 메모리를 반환한다.
 * 반환 하고자 하는 메모리의 memory pool name을 모르고 있다면 \a poolname 을
 * NULL로 할 수 있다.
 *
 * multithread에 안전하다.
 *
 * \param poolname	memory pool name
 * \param addr		memory start address
 */
void hma_free(const char *poolname, phys_addr_t addr)
{
	struct hma_pool *pool;

	debug("%pap on %s\n", &addr, poolname == NULL ? "<null>" : poolname);

	if (poolname == NULL) {
		struct list_head *now;

		list_for_each(now, &pool_list) {
			pool = container_of(now, struct hma_pool, list);

			if (_hma_free(pool, addr) == 0)
				return;
		}
	} else {
		/* search memory pool */
		pool = hma_pool_search(poolname);
		if (pool == NULL) {
			error("no such a pool name. %s\n", poolname);
			return;
		}

		if (_hma_free(pool, addr) == 0)
			return;
	}

	error("unknown address %pap\n", &addr);
	dump_stack();
	return;
}

EXPORT_SYMBOL(hma_free);

/**
 * \ingroup hma
 * \brief 사용 후 메모리를 반환한다.
 *
 * hma_allock() 혹은 hma_allock_user 등의 함수에 의해 할당받은 메모리를
 * 반환한다. 반환하고자 하는 메모리의 key 값을 이용해 해당 메모리를 반환한다.
 */
int hma_freek(unsigned int key)
{
	struct list_head *now;
	struct hma_chunk *chunk;
	unsigned long flag;

	chunk = NULL;
	spin_lock_irqsave(&key_lock, flag);
	list_for_each(now, &key_hash[key % KEY_HASH_SIZE]) {
		struct hma_chunk *t;

		t = container_of(now, struct hma_chunk, hash);
		if (t->key == key) {
			list_del(&t->hash);
			chunk = t;
			break;
		}
	}
	spin_unlock_irqrestore(&key_lock, flag);

	if (!chunk) {
		error("unknown key. 0x%x(%d)\n", key, key);
		return -1;
	}

	mutex_lock(&chunk->pool->lock);
	if (atomic_read(&chunk->users) > 0)
		_hma_free_chunk(chunk);
	else
		error("Oops\n");
	mutex_unlock(&chunk->pool->lock);

	return 0;
}

EXPORT_SYMBOL(hma_freek);

#ifndef __XTENSA__
static void *vmap_phys(phys_addr_t addr, unsigned long size, pgprot_t pgprot)
{
	unsigned int n_pages;
	void *vaddr;
	size_t page_offset = 0;
	struct page **pages;
	unsigned int start_pfn, i;

	if (!IS_ALIGNED((unsigned long)addr, PAGE_SIZE)) {
		page_offset = addr & ~PAGE_MASK;
		size += page_offset;
		error("address is not-page-aligned %pap\n", &addr);
	}

	start_pfn = __phys_to_pfn(addr & PAGE_MASK);

	WARN(!pfn_valid(start_pfn), "pfn is not valid");

	n_pages = PAGE_ALIGN(size) >> PAGE_SHIFT;
	pages = vmalloc(sizeof(struct page *) * n_pages);

	for (i = 0; i < n_pages; i++)
		pages[i] = pfn_to_page(start_pfn + i);

	vaddr = vmap(pages, n_pages, VM_MAP, pgprot) + page_offset;

	vfree(pages);

	return vaddr;
}

void *hma_map(phys_addr_t addr, unsigned long size)
{
	if (!pfn_valid(__phys_to_pfn(addr)))
		return ioremap_wc(addr, size);
	else
		return vmap_phys(addr, size, pgprot_writecombine(PAGE_KERNEL));
}

EXPORT_SYMBOL(hma_map);

void *hma_map_cache(phys_addr_t addr, unsigned long size)
{
#ifdef __XTENSA__
#define ioremap_cache(c,s)	ioremap(c,s)
#else
#if (LINUX_VERSION_CODE < KERNEL_VERSION(3, 13, 0))
#define ioremap_cache(c, s) ioremap_cached(c, s)
#endif
#endif

	if (!pfn_valid(__phys_to_pfn(addr)))
		return ioremap_cache(addr, size);
	else
		return vmap_phys(addr, size, PAGE_KERNEL);
}

EXPORT_SYMBOL(hma_map_cache);

void hma_unmap(void *ptr)
{
	unsigned long vaddr;

	if (!IS_ALIGNED((unsigned long)ptr, PAGE_SIZE))
		error("address is not-page-aligned vaddr:%p\n", ptr);

	vaddr = (unsigned long)ptr & PAGE_MASK;

	if (VMALLOC_START <= vaddr && vaddr < VMALLOC_END)
		vunmap((void *)vaddr);
}

EXPORT_SYMBOL(hma_unmap);
#endif

/* proc filesystem interface to dump the hma memory status */
static void *hma_seq_start(struct seq_file *m, loff_t * pos)
{
	struct hma_pool *pool;

	pool = m->private;

	if (pool->chunks_num <= (*pos))
		return NULL;

	return pool->chunks[(*pos)];
}

static void hma_seq_stop(struct seq_file *m, void *v)
{
	/* do nothing */
}

static void *hma_seq_next(struct seq_file *m, void *v, loff_t * pos)
{
	struct hma_pool *pool;

	(*pos)++;

	pool = m->private;
	if (pool->chunks_num <= (*pos))
		return NULL;

	return pool->chunks[(*pos)];
}

static int hma_seq_show(struct seq_file *m, void *v)
{
	struct hma_chunk *this;
	int users;

	this = v;

	users = atomic_read(&this->users);

	seq_printf(m, "%pap\t0x%07x\t%sused\t%d\t%s\n",
		   &this->addr, this->size,
		   users > 1 ? "" : "not",
		   this->key, this->user ? this->user : "<null>");

	return 0;
}

static struct seq_operations hma_seq_ops = {
	.start = hma_seq_start,
	.stop = hma_seq_stop,
	.next = hma_seq_next,
	.show = hma_seq_show,
};

static int chunk_comp(const void *a, const void *b)
{
	const struct hma_chunk **A, **B;

	A = (const struct hma_chunk **)a;
	B = (const struct hma_chunk **)b;

#if 0
	debug("comp %pap, %pap\n", &(*A)->addr, &(*B)->addr);
#endif

	return (int)((*A)->addr - (*B)->addr);
}

static void chunk_swap(void *a, void *b, int size)
{
	struct hma_chunk **A, **B, *t;

	A = (struct hma_chunk **)a;
	B = (struct hma_chunk **)b;

#if 0
	debug("swap %pap, %pap\n", &(*A)->addr, &(*B)->addr);
#endif

	t = *A;
	*A = *B;
	*B = t;
}

static int hma_proc_open(struct inode *inode, struct file *file)
{
	struct seq_file *seq;
	struct hma_pool *pool;
	int ret;

#if (LINUX_VERSION_CODE < KERNEL_VERSION(3,10,0))
	struct proc_dir_entry *dp;
	dp = PDE(inode);
	pool = dp->data;
#else
	pool = PDE_DATA(inode);
#endif

	ret = seq_open(file, &hma_seq_ops);
	if (ret < 0)
		return ret;

	seq = file->private_data;
	seq->private = pool;

	/* make chunk list */
	mutex_lock(&pool->lock);
	if (pool->chunks) {
		error("already opened?\n");
		ret = -EBUSY;
	} else {
		struct hma_chunk *c;
		struct list_head *now, *next;
		int num = 0;

		/* put all chunks to the using_list */
		debug("up in using list...\n");
		list_for_each(now, &pool->using_list) {
			c = container_of(now, struct hma_chunk, list);

			get_chunk_locked(pool, c);
			num++;
		}
		debug("up in free list...\n");
		list_for_each_safe(now, next, &pool->free_list) {
			c = container_of(now, struct hma_chunk, list);

			get_chunk_locked(pool, c);
			num++;
		}

		pool->chunks = kmalloc(num * sizeof(struct hma_chunk *),
				       GFP_KERNEL);
		if (pool->chunks) {
			num = 0;
			list_for_each(now, &pool->using_list) {
				pool->chunks[num] =
				    container_of(now, struct hma_chunk, list);
				num++;
			}

			sort(pool->chunks, num, sizeof(struct hma_chunk *),
			     chunk_comp, chunk_swap);

			pool->chunks_num = num;
		} else {
			error("Oops\n");
			ret = -ENOMEM;
		}
	}
	mutex_unlock(&pool->lock);

	if (ret < 0) {
		seq_release(inode, file);
		return ret;
	}

	return ret;
}

static int hma_proc_release(struct inode *inode, struct file *file)
{
	struct seq_file *seq;
	struct hma_pool *pool;
	int ret;
	int a;

	seq = file->private_data;
	pool = seq->private;

	/* release chunk list */
	mutex_lock(&pool->lock);
	for (a = 0; a < pool->chunks_num; a++)
		put_chunk_locked(pool, pool->chunks[a]);
	kfree(pool->chunks);
	pool->chunks = NULL;
	pool->chunks_num = 0;

	if (debug_level > 0) {
		struct hma_chunk *t;
		struct list_head *now;

		debug("using list...\n");
		list_for_each(now, &pool->using_list) {
			t = container_of(now, struct hma_chunk, list);
			debug("%p, %pap, 0x%07x(%d)\n", t,
			      &t->addr, t->size, t->size);
		}

		debug("free list...\n");
		list_for_each(now, &pool->free_list) {
			t = container_of(now, struct hma_chunk, list);
			debug("%p, %pap, 0x%07x(%d)\n", t,
			      &t->addr, t->size, t->size);
		}
	}
	mutex_unlock(&pool->lock);

	ret = seq_release(inode, file);

	return ret;
}

static struct file_operations hma_proc_fops = {
	.open = hma_proc_open,
	.read = seq_read,
	.llseek = seq_lseek,
	.release = hma_proc_release,
};

static int debug_show(struct seq_file *m, void *data)
{
	struct hma_pool *pool = m->private;

	int free_size;
	int max_available_size;

#define seq_print_hma(v,f)	seq_printf (m, #v"=%"#f"\n", pool->v)
#define seq_print_hma_(v,f,t)	seq_printf (m, #v"=%"#f"\n", t pool->v)
	mutex_lock(&pool->lock);
	seq_print_hma(name, s);
	seq_print_hma(fallback, s);
	seq_print_hma_(start, pap, &);
	seq_printf(m, "size=0x%x\n", pool->size);
	seq_printf(m, "peak=0x%x\n", pool->peak);
	seq_print_hma(disabled, d);
	seq_print_hma(alloc_maxtime, lld);
	seq_print_hma(alloc_time, lld);
	seq_print_hma(alloc_num, d);
	seq_print_hma(free_maxtime, lld);
	seq_print_hma(free_time, lld);
	seq_print_hma(free_num, d);
	mutex_unlock(&pool->lock);

	hma_pool_status(pool->name, hma_pool_status_free_size, &free_size);
	hma_pool_status(pool->name,
			hma_pool_status_max_available_size,
			&max_available_size);

	seq_printf(m, "free_size=0x%x\n", free_size);
	seq_printf(m, "max_available_size=0x%x\n", max_available_size);

	return 0;
}

static int hma_debug_open(struct inode *inode, struct file *file)
{
	int ret;
	struct hma_pool *pool;

#if (LINUX_VERSION_CODE < KERNEL_VERSION(3,10,0))
	struct proc_dir_entry *dp;
	dp = PDE(inode);
	pool = dp->data;

#else
	pool = PDE_DATA(inode);
#endif
	ret = single_open(file, debug_show, pool);

	return ret;
}

static ssize_t hma_debug_write(struct file *file,
			       const char __user * data, size_t size,
			       loff_t * off)
{
	char tmp[16];
	struct seq_file *seq = file->private_data;
	struct hma_pool *pool;

	if (size == 0)
		return 0;

	/* we only allow single write */
	if (*off != 0)
		return -EINVAL;

	memset(tmp, 0, ARRAY_SIZE(tmp));
	if (copy_from_user(tmp, data,
			   ARRAY_SIZE(tmp) < size ? ARRAY_SIZE(tmp) : size) > 0)
		return -EINVAL;
	tmp[ARRAY_SIZE(tmp) - 1] = 0;

	pool = seq->private;
	pool->debug_level = simple_strtoul(tmp, NULL, 0);
	info("set debug level %d for %s\n", pool->debug_level, pool->name);

	return size;
}

static int hma_debug_release(struct inode *inode, struct file *file)
{
	int ret;

	ret = single_release(inode, file);

	return ret;
}

static struct file_operations hma_debug_fops = {
	.open = hma_debug_open,
	.read = seq_read,
	.write = hma_debug_write,
	.llseek = seq_lseek,
	.release = hma_debug_release,
};

/**
 * \ingroup hma
 * \brief memory pool을 비 활성화 시킨다.
 *
 * disable 로 설정된 pool 은 해당 pool 에서 추가적인 메모리 할당이 안되도록
 * 한다.
 *
 * 일시적으로 해당 memory pool 을 사용하지 않을 때 사용한다.
 *
 * 해당 memory pool 에 hma_pool_fallback() 으로 설정된 fallback pool 에
 * 대해서는 유효하며, 현재 pool 이 disabled 인 경우 fallback pool 에서 다시
 * 할당을 시도한다.
 */
int hma_pool_disable(const char *name, bool disable)
{
	struct hma_pool *p;

	p = hma_pool_search(name);
	if (!p) {
		error("no such pool. %s\n", name);
		return -ENODEV;
	}

	pdebug(p, "change disabled property %d to %d\n", p->disabled, disable);
	info("change %s pool. disabled property %d to %d\n",
	     name, p->disabled, disable);
	p->disabled = disable;

	return 0;
}

EXPORT_SYMBOL(hma_pool_disable);

/**
 * \ingroup hma
 * \brief memory pool의 위치, 크기를 확인한다.
 */
int hma_pool_info(const char *name, phys_addr_t * start, int *size)
{
	struct hma_pool *p;

	p = hma_pool_search(name);
	if (!p) {
		error("no such pool. %s\n", name);
		return -ENODEV;
	}

	if (start)
		*start = p->start;
	if (size)
		*size = p->size;

	return 0;
}

EXPORT_SYMBOL(hma_pool_info);

static int get_free_size(struct hma_pool *pool)
{
	struct list_head *now;
	struct hma_chunk *chunk;

	int size = 0;

	mutex_lock(&pool->lock);
	list_for_each(now, &pool->free_list) {
		chunk = container_of(now, struct hma_chunk, list);

		size += chunk->size;
	}
	mutex_unlock(&pool->lock);

	return size;
}

static int get_max_available_size(struct hma_pool *pool)
{
	struct list_head *now;
	struct hma_chunk *chunk;

	int max = 0;

	mutex_lock(&pool->lock);
	list_for_each(now, &pool->free_list) {
		chunk = container_of(now, struct hma_chunk, list);

		if (chunk->size > max)
			max = chunk->size;
	}
	mutex_unlock(&pool->lock);

	return max;
}

/**
 * \ingroup hma
 * \brief 메모리 할당을 실패 했을 때 다른 pool 에서 할당 하도록 설정한다.
 *
 * hma_alloc() 함수 등을 이용해 메모리 할당을 시도할 때, \a name 이름의 pool 에서
 * 메모리 할당이 안될 경우 \a fallback pool 에서 다시 메모리 할당을 시도하게
 * 설정한다.
 */
int hma_pool_fallback(const char *name, const char *fallback)
{
	struct hma_pool *p;

	info("set fallback %s for %s\n", fallback, name);

	if (fallback == NULL) {
		error("no fallback.\n");
		return -EFAULT;
	}

	/* check name length */
	if (strlen(fallback) + 1 >= HMA_POOL_LEN) {
		error("too long name, %s\n", fallback);
		return -EINVAL;
	}

	p = hma_pool_search(name);
	if (!p) {
		error("no such pool. %s\n", name);
		return -ENODEV;
	}

	strncpy(p->fallback, fallback, sizeof(p->fallback));
	p->fallback[sizeof(p->fallback) - 1] = 0;

	return 0;
}

EXPORT_SYMBOL(hma_pool_fallback);

/**
 * \ingroup hma
 * \brief memory pool 의 상태를 읽는다
 *
 * type 매개변수에 따라 다음 값을 확인 할 수 있다.
 * - hma_pool_status_total_size
 *   pool 의 전체 크기를 리턴한다.
 * - hma_pool_status_free_size
 *   pool 의 남은 영역 함계를 리턴한다.
 * - hma_pool_status_max_available_size
 *   할당 가능한 가증 큰 메모리 크기를 리턴한다.
 */
int hma_pool_status(const char *name, hma_pool_status_t type, int *value)
{
	struct hma_pool *p;

	p = hma_pool_search(name);
	if (!p) {
		error("no such pool. %s\n", name);
		return -ENODEV;
	}

	if (value == NULL) {
		error("value is null.\n");
		return -EFAULT;
	}

	switch (type) {
	case hma_pool_status_total_size:
		*value = p->size;
		break;

	case hma_pool_status_free_size:
		*value = get_free_size(p);
		break;

	case hma_pool_status_max_available_size:
		*value = get_max_available_size(p);
		break;

	default:
		error("unknown type. %d\n", type);
		return -EFAULT;
	}

	return 0;
}

EXPORT_SYMBOL(hma_pool_status);

/**
 * \ingroup hma
 * \brief memory pool 이름에 alias 를 추가/삭제 한다
 *
 * alias 이름의 별칭을 추가한다. alias 이름은 name 이름의 hma pool 을 가리킨다.
 * alias 이름을 삭제하려면 name 을 NULL 로 호출한다.
 */
int hma_pool_alias(const char *alias, const char *name)
{
	struct list_head *now;
	struct hma_pool_alias *pool_alias;
	struct hma_pool *pool;

	/* check already registered alias and remove it */
	list_for_each(now, &pool_alias_list) {
		struct hma_pool_alias *t;
		t = container_of(now, struct hma_pool_alias, list);

		if (!strcmp(t->alias, alias)) {
			if (name) {
				error("cannot create alias, %s -> %s. "
				      "arleady exist, %s -> %s\n",
				      alias, name, t->alias, t->name);
				return -EBUSY;
			}

			debug("remove %s -> %s\n", t->alias, t->name);
			if (hma_proc_entry)
				remove_proc_entry(t->alias, hma_proc_entry);
			list_del(&t->list);
			kfree(t);
			return 0;
		}
	}
	if (!name) {
		error("cannot search alias %s\n", alias);
		return -EINVAL;
	}
	pool = hma_pool_search(name);
	if (!pool) {
		error("no such a pool for %s. cannat make %s -> %s\n",
		      name, alias, name);
		return -EINVAL;
	}

	/* check name length */
	if (strlen(alias) + 1 >= HMA_POOL_LEN) {
		error("too long name, %s\n", alias);
		return -EINVAL;
	}
	if (strlen(name) + 1 >= HMA_POOL_LEN) {
		error("too long name, %s\n", name);
		return -EINVAL;
	}

	/* make new alias */
	debug("add %s -> %s\n", alias, name);
	pool_alias = kcalloc(1, sizeof(*pool_alias), GFP_KERNEL);
	if (!pool_alias) {
		error("no mem\n");
		return -ENOMEM;
	}

	INIT_LIST_HEAD(&pool_alias->list);

	strncpy(pool_alias->alias, alias, sizeof(pool_alias->alias) - 1);
	strncpy(pool_alias->name, name, sizeof(pool_alias->name) - 1);
	pool_alias->pool = pool;
	list_add(&pool_alias->list, &pool_alias_list);
	if (hma_proc_entry)
		proc_symlink(alias, hma_proc_entry, name);

	return 0;
}

EXPORT_SYMBOL(hma_pool_alias);

/**
 * \ingroup hma
 * \brief memory pool을 등록한다.
 *
 * memory pool을 등록한다. memory pool은 여러개가 등록될 수 있으며, hardware
 * memory를 사용하고자 하는 곳에서 원하는 memory pool에서 hma_alloc() 함수를
 * 이용해 memory를 할당한다.
 *
 * 보통 플랫폼 초기화 과정이나 driver module 초기화 과정(insmod)에서 사용하며,
 * multithread에 대해 안전하지 않다.
 *
 * 등록된 memory pool은 hma_pool_unregister() 함수를 이용해 등록을 취소한다.
 *
 * \param name		memory pool name
 * \param start		start address of the memory pool
 * \param size		size of the memory pool
 */
int hma_pool_register_type(const char *name, phys_addr_t start, int size,
			   enum hma_pool_type ptype)
{
	struct hma_pool *pool;
	struct hma_chunk *chunk;
	bool cma_on = false;

#ifdef SUPPORT_CMA
	unsigned long pfn = __phys_to_pfn(start);

	/* check if start address is in the CMA area  */
	if (pfn_valid(pfn)) {
		if (is_zone_cma(page_zone(pfn_to_page(pfn))))
			cma_on = true;
	}
#endif
	/* check name length */
	if (strlen(name) + 1 >= HMA_POOL_LEN) {
		error("too long name, %s\n", name);
		return -EINVAL;
	}

	if (hma_pool_search(name)) {
		error("name %s already registered.\n", name);
		return -EBUSY;
	}

	/* allocate the pool structure and fill the parameter */
	pool = kcalloc(1, sizeof(*pool), GFP_KERNEL);
	if (pool == NULL)
		return -ENOMEM;
	strncpy(pool->name, name, sizeof(pool->name) - 1);
	pool->start = start;
	pool->size = size;
	pool->type = !cma_on && ptype != HMA_POOL ? HMA_POOL : ptype;
	debug("pool->type %d %s\n", pool->type, pool->name);
	mutex_init(&pool->lock);
	INIT_LIST_HEAD(&pool->free_list);
	INIT_LIST_HEAD(&pool->using_list);
	chunk = new_chunk(start, size);
	if (!chunk) {
		error("no mem\n");
		kfree(pool);
		return -ENOMEM;
	}

	/* add to the root */
	list_add(&chunk->list, &pool->free_list);
	list_add_tail(&pool->list, &pool_list);

	/* add proc entry */
	if (hma_proc_entry) {
		pool->dir_entry = proc_mkdir(name, hma_proc_entry);
		proc_create_data("status", 0440,
				 pool->dir_entry, &hma_proc_fops, pool);
		proc_create_data("debug", 0440,
				 pool->dir_entry, &hma_debug_fops, pool);
	} else
		pool->dir_entry = NULL;

	return 0;
}

EXPORT_SYMBOL(hma_pool_register_type);

/**
 * \ingroup hma
 * \brief memory pool을 등록한다.
 *
 * memory pool을 등록한다. memory pool은 여러개가 등록될 수 있으며, hardware
 * memory를 사용하고자 하는 곳에서 원하는 memory pool에서 hma_alloc() 함수를
 * 이용해 memory를 할당한다.
 *
 * 보통 플랫폼 초기화 과정이나 driver module 초기화 과정(insmod)에서 사용하며,
 * multithread에 대해 안전하지 않다.
 *
 * 등록된 memory pool은 hma_pool_unregister() 함수를 이용해 등록을 취소한다.
 *
 * \param name		memory pool name
 * \param start		start address of the memory pool
 * \param size		size of the memory pool
 */
int hma_pool_register(const char *name, phys_addr_t start, int size)
{
	return hma_pool_register_type(name, start, size, HMA_POOL);
}

EXPORT_SYMBOL(hma_pool_register);

static void hma_pool_free(struct hma_pool *pool)
{
	struct list_head *now, *next;
	struct hma_chunk *chunk;

	list_for_each_safe(now, next, &pool->using_list) {
		chunk = container_of(now, struct hma_chunk, list);
		_hma_free_chunk(chunk);
	}

	/* if not only one, BUG */
	now = &pool->free_list;
	WARN(!list_is_singular(&pool->free_list),
	     "only one free chunk expected\n");

	kfree(container_of(pool->free_list.next, struct hma_chunk, list));
}

/**
 * \ingroup hma
 * \brief memory pool을 더이상 사용하지 않게 등록을 취소한다.
 *
 * hma_pool_register() 함수를 이용해 등록한 memory pool을 더이상 사용하지
 * 않도록 한다. 현재 해당 memory pool에서 hma_alloc() 함수를 이용해 할당
 * 받은 메모리에 대해서는 더이상 메모리 관리의 책임을 지지 않는다.
 *
 * 보통 kernel driver module을 kernel에서 내릴 때(rmmod) 호출되며,
 * multithread에 대해 보호를 하지 않는다.
 *
 * \param name		memory pool name
 */
void hma_pool_unregister(const char *name)
{
	struct hma_pool *pool;
	struct list_head *now;

	/* TODO
	 * need to remove alias list for removing pool
	 */

	list_for_each(now, &pool_list) {
		pool = container_of(now, struct hma_pool, list);

		if (!strcmp(pool->name, name)) {
			list_del(&pool->list);

			if (hma_proc_entry) {
				remove_proc_entry("status", pool->dir_entry);
				remove_proc_entry("debug", pool->dir_entry);
				remove_proc_entry(name, hma_proc_entry);
			}

			hma_pool_free(pool);
			mutex_destroy(&pool->lock);
			kfree(pool);

			return;
		}
	}

	error("name, %s, not found\n", name);
}

EXPORT_SYMBOL(hma_pool_unregister);

#ifdef SUPPORT_CMA
static int cma_lock(struct hma_pool *pool)
{
	struct list_head *now;
	int ret;

	if (pool->type != CMA_POOL) {
		error("not a CMA pool. %s\n", pool->name);
		return -1;
	}

	mutex_lock(&pool->lock);
	info("lock cma for %s pool..\n", pool->name);
	list_for_each(now, &pool->using_list) {
		struct hma_chunk *c;

		c = container_of(now, struct hma_chunk, list);

		put_cma(c);
	}
	debug("alloc all..\n");
	ret = _get_cma(pool, pool->start, pool->size);
	if (ret < 0) {
		error("cannot lock CMA for %s pool.\n", pool->name);
		list_for_each(now, &pool->using_list) {
			struct hma_chunk *c;

			c = container_of(now, struct hma_chunk, list);

			if (get_cma(c) < 0)
				error("Oops. cannot get cma for %s. %pap, %d\n",
				      c->user, &c->addr, c->size);
		}
	} else
		debug("done...\n");
	mutex_unlock(&pool->lock);

	return ret;
}

static int cma_unlock(struct hma_pool *pool)
{
	struct list_head *now;
	int ret = 0;

	if (pool->type != CMA_POOL) {
		error("not a CMA pool. %s\n", pool->name);
		return -1;
	}

	mutex_lock(&pool->lock);
	info("unlock cma for %s pool..\n", pool->name);
	_put_cma(pool, pool->start, pool->size);
	debug("alloc allocated..\n");
	list_for_each(now, &pool->using_list) {
		struct hma_chunk *c;

		c = container_of(now, struct hma_chunk, list);

		if (get_cma(c) < 0) {
			error("Oops. cannot get cma for %s. %pap, %d\n",
			      c->user, &c->addr, c->size);
			ret = -1;
		}
	}
	debug("done...\n");
	mutex_unlock(&pool->lock);

	return ret;
}

int hma_pool_cma_lock(const char *name, bool lock)
{
	struct hma_pool *pool;
	struct list_head *now;

	list_for_each(now, &pool_list) {
		pool = container_of(now, struct hma_pool, list);

		if (!strcmp(pool->name, name)) {
			if (lock)
				return cma_lock(pool);
			else
				return cma_unlock(pool);
		}
	}

	error("name, %s, not found\n", name);

	return -1;
}
#else
int hma_pool_cma_lock(const char *name, bool lock)
{
	return 0;
}
#endif
EXPORT_SYMBOL(hma_pool_cma_lock);

/* something like pool="<poolname>:<poolbase>:<poolsize>,vdec:0x50000000:128M,jpeg:0x60000000:0x1000000" */
static char *pool;
module_param(pool, charp, 0440);

static char *get_a_pool(char *p,
			char **_name, phys_addr_t * _addr, unsigned int *_size)
{
	char *now, *name;
	phys_addr_t addr;
	unsigned int size;

	debug("pool: %s\n", p);

	if (*p == 0) {
		debug("end.\n");
		return NULL;
	}

	now = p;

	/* name */
	p = strchr(now, ':');
	if (!p) {
		error("wrong pool string. now:%s\n", now);
		return NULL;
	}

	name = kmalloc((p - now) + 1, GFP_KERNEL);
	if (!name) {
		error("Oops\n");
		return NULL;
	}

	strncpy(name, now, p - now);
	name[p - now] = 0;
	debug("name %s\n", name);

	/* address */
	now = p + 1;
	addr = (phys_addr_t) memparse(now, &p);
	if (*p != ':') {
		error("wrong addres. %s\n", now);
		kfree(name);
		return NULL;
	}

	/* size */
	now = p + 1;
	size = memparse(now, &p);
	if (!size) {
		error("wrong size. %s\n", now);
		kfree(name);
		return NULL;
	}
	if (*p != 0 && *p != ',') {
		error("wrong size. %s\n", now);
		kfree(name);
		return NULL;
	}

	info("got a pool %s from %pap(0x%x)\n", name, &addr, size);
	*_name = name;
	*_addr = addr;
	*_size = size;

	if (*p == 0)
		return p;
	else
		return p + 1;
}

/* something like alias="<alias1>:<poolname1>,<alias2>:<poolname2>,dpb:vdec" */
static char *alias;
module_param(alias, charp, 0440);

static char *get_an_alias(char *p, char **_alias, char **_name)
{
	char *now, *alias, *name;
	int len;

	debug("pool: %s\n", pool);

	if (*p == 0) {
		debug("end.\n");
		return NULL;
	}

	now = p;

	/* alias */
	p = strchr(now, ':');
	if (!p) {
		error("wrong alias string. now:%s\n", now);
		return NULL;
	}

	alias = kmalloc((p - now) + 1, GFP_KERNEL);
	if (!alias) {
		error("Oops\n");
		return NULL;
	}

	strncpy(alias, now, p - now);
	alias[p - now] = 0;
	debug("alias %s\n", alias);

	/* name */
	now = p + 1;
	p = strchr(now, ',');
	if (!p)
		len = strlen(now);
	else
		len = (p - now) + 1;
	name = kmalloc(len + 1, GFP_KERNEL);
	if (!name) {
		error("no mem\n");
		kfree(alias);
		return NULL;
	}

	strncpy(name, now, len);
	name[len] = 0;
	debug("name %s\n", name);

	info("got an alias %s -> %s\n", alias, name);
	*_alias = alias;
	*_name = name;

	if (!p)
		return NULL;
	return p + 1;
}

void hma_exit(void)
{
	struct list_head *now, *next;

	list_for_each_safe(now, next, &pool_list) {
		struct hma_pool *pool;

		pool = container_of(now, struct hma_pool, list);
		hma_pool_unregister(pool->name);
	}

	remove_proc_entry("hma", NULL);
}

int hma_init(void)
{
	char *now;
	int a;

	hma_proc_entry = proc_mkdir("hma", NULL);

	/* initialize hash list */
	for (a = 0; a < KEY_HASH_SIZE; a++)
		INIT_LIST_HEAD(&key_hash[a]);

	/* parse *pool string */
	now = pool;
	while (now && *now) {
		char *name;
		phys_addr_t addr;
		unsigned int size;

		name = NULL;
		addr = 0;
		size = 0;

		now = get_a_pool(now, &name, &addr, &size);
		if (name) {
			hma_pool_register(name, addr, size);
			kfree(name);
		} else {
			hma_exit();

			return -EINVAL;
		}
	}

	/* parse *alias string */
	now = alias;
	while (now && *now) {
		char *name;
		char *alias;

		alias = NULL;
		name = NULL;

		now = get_an_alias(now, &alias, &name);
		if (alias) {
			hma_pool_alias(alias, name);
			kfree(alias);
			kfree(name);
		} else {
			hma_exit();

			return -EINVAL;
		}
	}

	return 0;
}
