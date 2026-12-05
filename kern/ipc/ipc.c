/*
 * ipc.c
 *
 *  Created on: Sep 28, 2026
 *      Author: HP
 */
#include <kern/ipc/ipc.h>
#include <inc/queue.h>
#include <error.h>
#include <inc/ipc.h>
#include <kern/proc/user_environment.h>
#include <inc/environment_definitions.h>
//==================================================================================//
//============================== GIVEN FUNCTIONS ===================================//
//==================================================================================//
/******************************************************************************/
//TODO: [PROJECT'26.IM#5] IPC#2 - [0] GIVEN FUNCTIONS
//=============================
// [1] Allocate MailboxHandle:
//=============================
//Allocate MailboxHandle object from the local storage of the given env
//Return:
//	a) if found: new MailboxHandle object
//	b) else: NULL
struct MailboxHandle* allocate_mailbox_handle(struct Env* e)
{
	struct MailboxHandle* handle = LIST_FIRST(&(e->__fmbhl__));
	if (handle == NULL) return NULL;
	LIST_REMOVE(&(e->__fmbhl__), handle);
	return handle;
}
//===========================
// [2] Free MailboxHandle:
//===========================
//Free MailboxHandle object by adding it to the local storage of the given env
void free_mailbox_handle(struct Env* e, struct MailboxHandle* mailboxHandle)
{
	if (mailboxHandle == NULL) return ;
	memset(mailboxHandle, 0, sizeof(struct MailboxHandle));
	LIST_INSERT_HEAD(&(e->__fmbhl__), mailboxHandle);
}
/******************************************************************************/

//=====================================================================================//
//============================== REQUIRED FUNCTIONS ===================================//
//=====================================================================================//

/**********************/
/*Kernel IPC Functions*/
/**********************/
int ipc_create_env_mailbox(struct Env *e, uint32 mailboxSize)
{
	//TODO: [PROJECT'26.IM#4] IPC#1 - [2] ipc_create_env_mailbox
	//Your code is here
	//Comment the following line
	//warn("Not Implemented Yet!");
	//Note: this function already called in initialize_environment(...)
	struct Mailbox* myMailbox;
	myMailbox->ownerID = e->env_id;
	myMailbox->msgsCnt = 0;
	myMailbox->msgsMaxCnt = mailboxSize;
	if(myMailbox == NULL){
		return E_NO_MEM;
	}
	return 0;
}
int ipc_delete_env_mailbox(struct Env *e)
{
	//TODO: [PROJECT'26.IM#4] IPC#1 - [3] ipc_delete_env_mailbox
	//Your code is here
	//Comment the following line
	//panic("ipc_delete_env_mailbox() is not implemented yet...!!");
	if(e->myMailBox == NULL){
		return E_MB_NOT_EXIST;
	}
	struct Mailbox *mb = e->myMailBox;
	LIST_REMOVE(mb->messages,mb);
	for(int i =0;i<MB_MAX_MESSAGES;i++){
		struct Message *msg = LIST_FIRST(&(mb->messages));
		        LIST_REMOVE(&(mb->messages), msg);
		        kfree(msg);
			}
	mb=NULL;
}
int ipc_get_mailbox(uint32 mailboxHandle, struct Mailbox **mb, uint8 connectType)
{
	//TODO: [PROJECT'26.IM#5] IPC#2 - [5] ipc_get_mailbox
	//Your code is here
	//Comment the following line
	//panic("ipc_get_mailbox() is not implemented yet...!!");
	/* Get a pointer to the mailbox object using the info from the given handle
	 * "mb" is a return param (passed by reference)
	 */
	if (mb == NULL)
	        return E_MB_NOT_EXIST;
	    struct Env *e;
	    if (e == NULL)
	        return E_MB_NOT_EXIST;
	    struct MailboxHandle *handle = (struct MailboxHandle *)mailboxHandle;
	    if (handle == NULL)
	        return E_MB_NOT_EXIST;
	    *mb = handle->mailboxVA;
	    if (*mb == NULL)
	        return E_MB_NOT_EXIST;
	    return 0;
}

/*************************/
/*Kernel IPC System Calls*/
/*************************/
int sys_ipc_send(uint32 destMailboxHandle, struct Message *msg)
{
	//TODO: [PROJECT'26.IM#4] IPC#1 - [5] sys_ipc_send
	//Your code is here
	//Comment the following line
	//panic("sys_ipc_send() is not implemented yet...!!");
	    struct Mailbox *mb = NULL;
	    struct Env *destEnv = NULL;
	    struct Message *newMsg = NULL;
	    int ret;
	    if (msg == NULL)
	        return E_MB_OPER_FAILED;
	    if (msg->length > MSG_MAX_SIZE)
	        return E_MB_INV_MSG;
	    if (destMailboxHandle == 0)
	    {
	        ret = envid2env(msg->receiverID, &destEnv, 0);
	        if (ret != 0 || destEnv == NULL)
	            return E_MB_NOT_EXIST;
	        mb = destEnv->myMailBox;
	    }
	    else
	    {
	        ret = ipc_get_mailbox(destMailboxHandle, &mb, MSG_SEND_INV_MB);
	        if (ret != 0)
	            return ret;
	    }
	    if (mb == NULL)
	        return E_MB_NOT_EXIST;
	    int registered = 0;
	    for (int i = 0; i < MB_MAX_SENDERS; i++)
	    {
	        if (mb->senders[i] == curenv)
	        {
	            registered = 1;
	            break;
	        }
	    }
	    if (!registered)
	        return E_MB_INV_REQUEST;
	    while (mb->msgsCnt >= mb->msgsMaxCnt)
	    {
	        channel_sleep(&mb->blockedSenders);
	    }
	    newMsg = kmalloc(sizeof(struct Message));
	    if (newMsg == NULL)
	        return E_NO_MEM;
	    memcpy(newMsg, msg, sizeof(struct Message));
	    newMsg->senderID = curenv->env_id;
	    LIST_INSERT_TAIL(&(mb->messages), newMsg);
	    mb->msgsCnt++;
	    channel_wakeup_one(&mb->blockedReceivers);
	    return 0;
}
int sys_ipc_receive(uint32 srcMailboxHandle, struct Message *msg)
{
	//TODO: [PROJECT'26.IM#4] IPC#1 - [7] sys_ipc_receive
	//Your code is here
	//Comment the following line
	//panic("sys_ipc_receive() is not implemented yet...!!");
	 struct Mailbox *mb = NULL;
	    struct Env *srcEnv = NULL;
	    struct Message *receivedMsg = NULL;
	    int ret;
	    if (msg == NULL)
	        return E_MB_OPER_FAILED;
	    if (srcMailboxHandle == 0)
	    {
	        ret = envid2env(msg->senderID, &srcEnv, 0);
	        if (ret != 0 || srcEnv == NULL)
	            return E_MB_NOT_EXIST;
	        mb = srcEnv->myMailBox;
	    }
	    else
	    {
	        ret = ipc_get_mailbox(srcMailboxHandle, &mb, MSG_RCV_INV_MB);
	        if (ret != 0)
	            return ret;
	    }
	    if (mb == NULL)
	        return E_MB_NOT_EXIST;
	    int registered = 0;
	    for (int i = 0; i < MB_MAX_RECEIVERS; i++)
	    {
	        if (mb->receivers[i] == curenv->env_id)
	        {
	            registered = 1;
	            break;
	        }
	    }
	    if (!registered)
	        return E_MB_INV_REQUEST;
	    while (mb->msgsCnt == 0)
	    {
	        channel_sleep(&mb->blockedReceivers);
	    }
	    receivedMsg = LIST_FIRST(&(mb->messages));
	    if (receivedMsg == NULL)
	        return E_MB_NOT_EXIST;
	    LIST_REMOVE(&(mb->messages), receivedMsg);
	    mb->msgsCnt--;
	    channel_wakeup_one(&mb->blockedSenders);
	    if (mb->msgsCnt == 0)
	    {
	        channel_wakeup_all(&mb->blockedSenders);
	    }
	    msg->senderID   = receivedMsg->senderID;
	    msg->receiverID = receivedMsg->receiverID;
	    msg->type       = receivedMsg->type;
	    msg->length     = receivedMsg->length;
	    memcpy(msg->data, receivedMsg->data, receivedMsg->length);
	    kfree(receivedMsg);
	    return 0;
}
int sys_ipc_create_mailbox(char *mailboxName)
{
	//TODO: [PROJECT'26.IM#5] IPC#2 - [1] sys_ipc_create_mailbox
	//Your code is here
	//Comment the following line
	//panic("sys_ipc_create_mailbox() is not implemented yet...!!");
	struct Mailbox *mb = NULL ;
	struct MailboxHandle_List mailbox_handles_list;
	if(mb != NULL){return E_MB_EXIST;}
	mb->name = mailboxName;
	if(mb==NULL){
		return E_NO_MEM;
	}
	struct MailboxHandle *mbHandle;
	LIST_HEAD(MailBoxList, Mailbox);
	LIST_HEAD(MailboxHandle_List, MailboxHandle);
	if( mailbox_list->size >= MB_MAX_LIST_SIZE){return E_MB_LIST_FULL;}
	if(mailbox_handles_list->size >= MB_MAX_HANDLES){return E_MB_HANDLES_FULL;}
	return 0;
}

int sys_ipc_delete_mailbox(uint32 mailboxHandle)
{
	//TODO: [PROJECT'26.IM#5] IPC#2 - [2] sys_ipc_delete_mailbox
	//Your code is here
	//Comment the following line
	//panic("sys_ipc_delete_mailbox() is not implemented yet...!!");
	    struct Mailbox *mb;
	    int ret;
	    ret = ipc_get_mailbox(mailboxHandle, &mb);
	    if (ret != 0)
	        return ret;
	    while (!LIST_EMPTY(&mb->messages))
	    {
	        struct Message *msg = LIST_FIRST(&mb->messages);
	        kfree(msg);
	    }
	    for (int i = 0; i < MB_MAX_SENDERS; i++)
	    {
	        if (mb->senders[i] != 0)
	        {
	            struct Env *env;
	            envid2env(mb->senders[i], &env, 0);

	            if (env != NULL)
	            {
	                free_mailbox_handle(env, mb);
	            }
	        }
	    }
	    for (int i = 0; i < MB_MAX_RECEIVERS; i++)
	    {
	        if (mb->receivers[i] != 0)
	        {
	            struct Env *env;
	            envid2env(mb->receivers[i], &env, 0);

	            if (env != NULL)
	            {
	                free_mailbox_handle(env, mb);
	            }
	        }
	    }
	    memset(mb, 0, sizeof(struct Mailbox));
	    kfree(mb);
	    return 0;
}

int sys_ipc_connect(uint32 ownerID, char *mailboxName, uint8 connectType)
{
	//TODO: [PROJECT'26.IM#5] IPC#2 - [3] sys_ipc_connect
	//Your code is here
	//Comment the following line
	//panic("sys_ipc_connect() is not implemented yet...!!");
	    struct Mailbox *mb = NULL;
	    struct MailboxHandle *handle;
	    int ret;
	    LIST_FOREACH(mb, &mailbox_list, Mailbox)
	    {
	        if (mb->ownerID == ownerID &&
	     strcmp(mb->name, mailboxName) == 0)
	        {
	            break;
	        }
	    }
	    if (mb == NULL)
	        return E_MB_NOT_EXIST;
	    if (curenv->env_id == mb->ownerID)
	        return E_MB_INV_REQUEST;
	    if (connectType == CONNECT_SENDER)
	    {   int i;
	        for ( i= 0; i < MB_MAX_SENDERS; i++)
	        {
	            if (mb->senders[i] == 0)
	                break;
	        }
	        mb->senders[i] = curenv->env_id;
	    }
	    else if (connectType == CONNECT_RECEIVER)
	    {
 	        int i;
	        for (i = 0; i < MB_MAX_RECEIVERS; i++)
	        {
	            if (mb->receivers[i] == 0)
	                break;
	        }
	        mb->receivers[i] = curenv->env_id;
	    }
	    else
	    {
	        return E_MB_INV_REQUEST;
	    }
	    handle = allocate_mailbox_handle(curenv);
	    if (handle == NULL)
	        return E_MB_HANDLES_FULL;
	    handle->mailboxVA = mb;
	    handle->connectionType = connectType;
	    LIST_INSERT_HEAD(&curenv->__fmbhl__, handle);
	    return ((uint32)handle & ~(1U << 31));
}

int sys_ipc_disconnect(uint32 mailboxHandle)
{
	//TODO: [PROJECT'26.IM#5] IPC#2 - [4] sys_ipc_disconnect
	//Your code is here
	//Comment the following lin
	//panic("sys_ipc_disconnect() is not implemented yet...!!");
	   struct MailboxHandle *handle =
	        (struct MailboxHandle *)mailboxHandle;
	    if (handle == NULL)
	        return E_MB_NOT_EXIST;
	    free_mailbox_handle(curenv, handle);
	    return 0;
}

int sys_ipc_broadcast(uint32 destMailboxHandle, struct Message *msg)
{
	//TODO: [PROJECT'26.IM#5] IPC#2 - [7] sys_ipc_broadcast
	//Your code is here
	//Comment the following line
	//panic("sys_ipc_broadcast() is not implemented yet...!!");
	if (msg == NULL)
	        return E_MB_OPER_FAILED;
	    if (msg->length > MSG_MAX_SIZE)
	        return E_MB_INV_MSG;
	    struct Mailbox *mb = NULL;
	    int ret = ipc_get_mailbox(destMailboxHandle, &mb, 0);
	    if (ret != 0)
	        return ret;
	    msg->senderID = curenv->env_id;
	    LIST_INSERT_TAIL(&(mb->messages), msg);
	    mb->msgsCnt++;
	    return 0;
}
