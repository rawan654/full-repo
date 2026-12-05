#include <inc/lib.h>
#define BUDDY_PAGE 0xFFFFFFFF
#define NUM_HEAP_PAGES ((USER_HEAP_MAX - USER_HEAP_START) / PAGE_SIZE)
#define MAX_FREE_AREAS 1024

static uint32 page_info[NUM_HEAP_PAGES];

struct free_area
{
    uint32 start_address;
    uint32 num_of_freePages;
    LIST_ENTRY(free_area) prev_next_info;
};

LIST_HEAD(free_area_list,free_area);

static struct free_area_list free_areas;
static struct free_area node_storage[MAX_FREE_AREAS];
static struct free_area* free_nodes[MAX_FREE_AREAS];
static int top_index = 0;
static int is_heap_init = 0;


/************************************************************************************/
//==================================================================================//
//============================== GIVEN FUNCTIONS ===================================//
//==================================================================================//
//TODO: [PROJECT'26.IM#2] USER HEAP - [0] GIVEN FUNCTION
int __firstTimeFlag = 1;
void uheap_init()
{
	if(__firstTimeFlag)
	{
		buddy_init();
		uheapPlaceStrategy = sys_get_uheap_strategy();
		uheapPageAllocStart = USER_HEAP_START;
		uheapPageAllocBreak = USER_HEAP_START;
		__firstTimeFlag = 0;
	}
}
/************************************************************************************/

//==================================================================================//
//============================ REQUIRED FUNCTIONS ==================================//
//==================================================================================//

/**************************************************/
/* BLOCK ALLOCATOR */
/**************************************************/
//=================================
// [1] CREATE NEW BUDDY SPACE:
//=================================
void* create_buddy_space()
{
	//TODO: [PROJECT'26.IM#2] USER HEAP - [1] create_buddy_space
	//Your code is here
	//Comment the following line
	//panic("create_buddy_space() is not implemented yet...!!");

	    if (!is_heap_init){

	        LIST_INIT(&free_areas);
	        for (int i = 0; i < MAX_FREE_AREAS; i++){
	        	free_nodes[top_index] = &node_storage[i];
	            top_index++;
	        }
	        is_heap_init = 1;
	    }

	    struct free_area *exact = NULL,
	    		         *worst = NULL,
				         *it = NULL;

	    uint32 va;


	    LIST_FOREACH(it,&free_areas,free_area)
	    {
	        if (it->num_of_freePages == 1)
	        {
	            exact=it;
	            break;
	        }
	        if (it->num_of_freePages > 1 && (worst == NULL || it->num_of_freePages > worst->num_of_freePages))
	            worst=it;
	    }

	    if (exact!=NULL)
	    {
	        va = exact->start_address;
	        LIST_REMOVE(&free_areas , exact);
	        free_nodes[top_index]=exact;
	        top_index++;
	    }
	    else if (worst!=NULL)
	    {
	        va=worst->start_address;
	        worst->start_address+=PAGE_SIZE;
	        worst->num_of_freePages-= 1;
	    }
	    else
	    {
	        if (USER_HEAP_MAX-uheapPageAllocBreak<PAGE_SIZE)
	            return NULL;
	        va=uheapPageAllocBreak;
	        uheapPageAllocBreak+=PAGE_SIZE;
	    }

	    sys_allocate_user_mem(va, PAGE_SIZE);
	    page_info[(va - USER_HEAP_START) / PAGE_SIZE] = BUDDY_PAGE;
	    return (void*)va;
	}

//=================================
// [2] DELETE EXISTING BUDDY SPACE:
//=================================
void  delete_buddy_space(void *va)
{
	//TODO: [PROJECT'26.IM#2] USER HEAP - [2] delete_buddy_space
	//Your code is here
	//Comment the following line
	//panic("delete_buddy_space() is not implemented yet...!!");
	if((uint32)va%PAGE_SIZE!=0)
		return;
	if((uint32)va<USER_HEAP_START||(uint32)va>=uheapPageAllocBreak)
		return;
	if(page_info[((uint32)va-USER_HEAP_START)/PAGE_SIZE]!=BUDDY_PAGE)
		return;

	sys_free_user_mem((uint32)va,PAGE_SIZE);

	page_info[((uint32)va-USER_HEAP_START)/PAGE_SIZE]=0;


	struct free_area *prev=NULL,
			         *next=NULL,
					 *it=NULL;
	LIST_FOREACH(it,&free_areas,free_area){
		if(it->start_address+it->num_of_freePages*PAGE_SIZE==(uint32)va){
			prev=it;
		}
		else if(it->start_address==(uint32)va+PAGE_SIZE){
			next=it;
		}
		if(prev!=NULL && next!=NULL)
			break;
	}
	uint32 new_start = (uint32)va;
	uint32 new_pages = 1;

	if (prev!=NULL){
	    new_start=prev->start_address;
	    new_pages+=prev->num_of_freePages;
	    LIST_REMOVE(&free_areas,prev);
	    free_nodes[top_index]=prev;
	    top_index++;
	}
	if (next!=NULL){
	    new_pages+=next->num_of_freePages;
	    LIST_REMOVE(&free_areas,next);
	    free_nodes[top_index]=next;
	    top_index++;
	}
	if (new_start+new_pages*PAGE_SIZE==uheapPageAllocBreak){
	    uheapPageAllocBreak = new_start;
	    return;
	}
	if (top_index == 0)
	    return;
	top_index--;
	struct free_area *n = free_nodes[top_index];
	n->start_address = new_start;
	n->num_of_freePages = new_pages;
	LIST_INSERT_TAIL(&free_areas, n);
}


/**************************************************/
/* PAGE ALLOCATOR */
/**************************************************/
//=================================
// [3] ALLOCATE SPACE IN USER HEAP:
//=================================

void* malloc(uint32 size)
{
	//==============================================================
	//DON'T CHANGE THIS CODE========================================
	uheap_init();
	if (size == 0) return NULL ;
	//==============================================================
	//TODO: [PROJECT'26.IM#2] USER HEAP - [3] malloc
	//Your code is here
	//Comment the following line
	//panic("malloc() is not implemented yet...!!");
	if(size<= DYN_ALLOC_MAX_BLOCK_SIZE){
		void *p=alloc_block(size);
		if(p!=NULL)
			return p;

		void *v=create_buddy_space();
		if(v==NULL)
			return NULL;

		struct BlockMetaData *block1 = (struct BlockMetaData *)v;
		block1->level = BUDDY_UPPER_LEVEL;
		block1->is_free = 1;
		LIST_INSERT_HEAD(&freeBlockLists[BUDDY_UPPER_LEVEL], block1);

		struct BlockMetaData *block2 =(struct BlockMetaData *)((uint32)v + BLOCK_SIZE(BUDDY_UPPER_LEVEL));
		block2->level = BUDDY_UPPER_LEVEL;
		block2->is_free = 1;
		LIST_INSERT_HEAD(&freeBlockLists[BUDDY_UPPER_LEVEL], block2);

		return alloc_block(size);
	}

	//if(size>DYN_ALLOC_MAX_BLOCK_SIZE){
		if (!is_heap_init)
		{
			LIST_INIT(&free_areas);
			for (int i = 0; i < MAX_FREE_AREAS; i++)
			{
				free_nodes[top_index] = &node_storage[i];
				top_index++;
			}
			is_heap_init = 1;
		}
		if (size > USER_HEAP_MAX - USER_HEAP_START)
			return NULL;

		uint32 required_pages=ROUNDUP(size,PAGE_SIZE)/PAGE_SIZE;
		struct free_area *exact = NULL, *worst = NULL, *it = NULL;
		uint32 va;

		LIST_FOREACH(it, &free_areas, free_area)
		{
			if (it->num_of_freePages == required_pages)
			{
				exact = it;
				break;
			}
			if (it->num_of_freePages > required_pages &&(worst == NULL || it->num_of_freePages > worst->num_of_freePages))
				worst = it;
		}
		if(exact!=NULL){
		 va = exact->start_address;
		 LIST_REMOVE(&free_areas, exact);
		 free_nodes[top_index] = exact;
		 top_index++;
		}

		else if(worst!=NULL){
		va = worst->start_address;
		worst->start_address += required_pages * PAGE_SIZE;
		worst->num_of_freePages -= required_pages;
		}

		else{
		if (USER_HEAP_MAX - uheapPageAllocBreak < required_pages * PAGE_SIZE)
			return NULL;
		va = uheapPageAllocBreak;
		uheapPageAllocBreak += required_pages * PAGE_SIZE;
		}

		sys_allocate_user_mem(va, required_pages * PAGE_SIZE);

		page_info[(va - USER_HEAP_START) / PAGE_SIZE] = required_pages;

		return (void*)va;
	}



//=================================
// [4] FREE SPACE FROM USER HEAP:
//=================================
void free(void* virtual_address)
{
	//TODO: [PROJECT'26.IM#2] USER HEAP - [5] free
	//Your code is here
	//Comment the following line
	//panic("free() is not implemented yet...!!");


	if((uint32)virtual_address<USER_HEAP_START||(uint32)virtual_address>=uheapPageAllocBreak)
			return;
	if(page_info[((uint32)virtual_address - USER_HEAP_START) / PAGE_SIZE]==BUDDY_PAGE){
		free_block(virtual_address);
		uint32 page_address = ROUNDDOWN((uint32)virtual_address, PAGE_SIZE);
		struct BlockMetaData *b1 = (struct BlockMetaData *)page_address;
		struct BlockMetaData *b2 =(struct BlockMetaData *)(page_address + BLOCK_SIZE(BUDDY_UPPER_LEVEL));

	if (b1->is_free && b1->level == BUDDY_UPPER_LEVEL &&b2->is_free && b2->level == BUDDY_UPPER_LEVEL){
		LIST_REMOVE(&freeBlockLists[BUDDY_UPPER_LEVEL], b1);
		LIST_REMOVE(&freeBlockLists[BUDDY_UPPER_LEVEL], b2);
		delete_buddy_space((void *)page_address);}
	return;
	}
	if ((uint32)virtual_address % PAGE_SIZE != 0 || page_info[((uint32)virtual_address - USER_HEAP_START) / PAGE_SIZE] == 0)
			return;
	uint32 pages = page_info[((uint32)virtual_address - USER_HEAP_START) / PAGE_SIZE];
		sys_free_user_mem((uint32)virtual_address, pages * PAGE_SIZE);
		page_info[((uint32)virtual_address - USER_HEAP_START) / PAGE_SIZE] = 0;

		struct free_area *prev = NULL, *next = NULL, *it = NULL;
			LIST_FOREACH(it, &free_areas, free_area)
			{
				if (it->start_address + it->num_of_freePages * PAGE_SIZE == (uint32)virtual_address)
					prev = it;
				else if (it->start_address == (uint32)virtual_address + pages * PAGE_SIZE)
					next = it;
				if (prev != NULL && next != NULL)
					break;
			}

	uint32 new_start = (uint32)virtual_address;
	uint32 new_pages = pages;

	 if (prev!=NULL){

		new_start = prev->start_address;
		new_pages += prev->num_of_freePages;
		LIST_REMOVE(&free_areas, prev);
		free_nodes[top_index] = prev;
		top_index++;}

	if(next!=NULL){

	 new_pages += next->num_of_freePages;
	LIST_REMOVE(&free_areas, next);
	free_nodes[top_index] = next;
	top_index++;}


	if (new_start + new_pages * PAGE_SIZE == uheapPageAllocBreak)
		{
			uheapPageAllocBreak = new_start;
			return;
		}

	if (top_index == 0)
			return;
		top_index--;
		struct free_area *n = free_nodes[top_index];
		n->start_address = new_start;
		n->num_of_freePages = new_pages;
		LIST_INSERT_TAIL(&free_areas, n);


	}




//=================================
// [5] ALLOCATE SHARED VARIABLE:
//=================================
void* smalloc(char *sharedVarName, uint32 size, uint8 isWritable)
{
	//==============================================================
	//DON'T CHANGE THIS CODE========================================
	uheap_init();
	if (size == 0) return NULL ;
	//==============================================================

	//TODO: [PROJECT'26.IM#6] SHARED MEMORY - [3] smalloc
	//Your code is here
	//Comment the following line
	panic("smalloc() is not implemented yet...!!");
}

//========================================
// [6] SHARE ON ALLOCATED SHARED VARIABLE:
//========================================
void* sget(int32 ownerEnvID, char *sharedVarName)
{
	//==============================================================
	//DON'T CHANGE THIS CODE========================================
	uheap_init();
	//==============================================================

	//TODO: [PROJECT'26.IM#6] SHARED MEMORY - [5] sget
	//Your code is here
	//Comment the following line
	panic("sget() is not implemented yet...!!");
}


//==================================================================================//
//============================== BONUS FUNCTIONS ===================================//
//==================================================================================//
//=================================
// FREE SHARED VARIABLE:
//=================================
void sfree(void* virtual_address)
{
	//TODO: [PROJECT'26.BONUS#4] EXIT #2 - [3] Free Shared Variables (sfree)
	//Your code is here
	//Comment the following line
	panic("sfree() is not implemented yet...!!");
}
