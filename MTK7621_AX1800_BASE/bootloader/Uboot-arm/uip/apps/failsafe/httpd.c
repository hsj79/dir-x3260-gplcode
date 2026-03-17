/**
 * \addtogroup apps
 * @{
 */

/**
 * \defgroup httpd Web server
 * @{
 * The uIP web server is a very simplistic implementation of an HTTP
 * server. It can serve web pages and files from a read-only ROM
 * filesystem, and provides a very small scripting language.

 */

/**
 * \file
 *         Web server
 * \author
 *         Adam Dunkels <adam@sics.se>
 */


/*
 * Copyright (c) 2004, Adam Dunkels.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the name of the Institute nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE INSTITUTE AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE INSTITUTE OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 * This file is part of the uIP TCP/IP stack.
 *
 * Author: Adam Dunkels <adam@sics.se>
 *
 * $Id: //WIFI_SOC/MP/SDK_5_0_0_0/Uboot/uip/apps/webserver/httpd.c#1 $
 */

#include "uip.h"
#include "httpd.h"
#include "httpd-fs.h"
#include "httpd-cgi.h"
#include "http-strings.h"

#include <common.h>
#include <command.h>

#define STATE_WAITING 0
#define STATE_OUTPUT  1

#define ISO_nl      0x0a
#define ISO_cr      0x0d
#define ISO_space   0x20
#define ISO_bang    0x21
#define ISO_percent 0x25
#define ISO_period  0x2e
#define ISO_slash   0x2f
#define ISO_colon   0x3a

extern int finish;
char content_boundary[80]; /* winfred: length should be the same as inputbuf */

/*---------------------------------------------------------------------------*/
static unsigned short
generate_part_of_file(void *state)
{
  struct httpd_state *s = (struct httpd_state *)state;

  if(s->file.len > uip_mss()) {
    s->len = uip_mss();
  } else {
    s->len = s->file.len;
  }
  memcpy(uip_appdata, s->file.data, s->len);
  
  return s->len;
}
/*---------------------------------------------------------------------------*/
static
PT_THREAD(send_file(struct httpd_state *s))
{
  PSOCK_BEGIN(&s->sout);
  
  do {
    PSOCK_GENERATOR_SEND(&s->sout, generate_part_of_file, s);
    s->file.len -= s->len;
    s->file.data += s->len;
  } while(s->file.len > 0);
      
  PSOCK_END(&s->sout);
}
/*---------------------------------------------------------------------------*/
static
PT_THREAD(send_part_of_file(struct httpd_state *s))
{
  PSOCK_BEGIN(&s->sout);

  PSOCK_SEND(&s->sout, s->file.data, s->len);
  
  PSOCK_END(&s->sout);
}
/*---------------------------------------------------------------------------*/
static void
next_scriptstate(struct httpd_state *s)
{
  char *p;
  p = strchr(s->scriptptr, ISO_nl) + 1;
  s->scriptlen -= (unsigned short)(p - s->scriptptr);
  s->scriptptr = p;
}
/*---------------------------------------------------------------------------*/
static
PT_THREAD(handle_script(struct httpd_state *s))
{
  char *ptr;
  
  PT_BEGIN(&s->scriptpt);


  while(s->file.len > 0) {

    /* Check if we should start executing a script. */
    if(*s->file.data == ISO_percent &&
       *(s->file.data + 1) == ISO_bang) {
      s->scriptptr = s->file.data + 3;
      s->scriptlen = s->file.len - 3;
      if(*(s->scriptptr - 1) == ISO_colon) {
	httpd_fs_open(s->scriptptr + 1, &s->file);
	PT_WAIT_THREAD(&s->scriptpt, send_file(s));
      } else {
	PT_WAIT_THREAD(&s->scriptpt,
		       httpd_cgi(s->scriptptr)(s, s->scriptptr));
      }
      next_scriptstate(s);
      
      /* The script is over, so we reset the pointers and continue
	 sending the rest of the file. */
      s->file.data = s->scriptptr;
      s->file.len = s->scriptlen;
    } else {
      /* See if we find the start of script marker in the block of HTML
	 to be sent. */

      if(s->file.len > uip_mss()) {
	s->len = uip_mss();
      } else {
	s->len = s->file.len;
      }

      if(*s->file.data == ISO_percent) {
	ptr = strchr(s->file.data + 1, ISO_percent);
      } else {
	ptr = strchr(s->file.data, ISO_percent);
      }
      if(ptr != NULL &&
	 ptr != s->file.data) {
	s->len = (int)(ptr - s->file.data);
	if(s->len >= uip_mss()) {
	  s->len = uip_mss();
	}
      }
      PT_WAIT_THREAD(&s->scriptpt, send_part_of_file(s));
      s->file.data += s->len;
      s->file.len -= s->len;
      
    }
  }
  
  PT_END(&s->scriptpt);
}
/*---------------------------------------------------------------------------*/
static
PT_THREAD(send_headers(struct httpd_state *s, const char *statushdr))
{
  char *ptr;
	//printf("send_headers()\n");
  PSOCK_BEGIN(&s->sout);

  PSOCK_SEND_STR(&s->sout, statushdr);

  ptr = strrchr(s->filename, ISO_period);
  if(ptr == NULL) {
//printf("ptr == NULL\n");
    PSOCK_SEND_STR(&s->sout, http_content_type_binary);
  } else if(strncmp(http_html, ptr, 5) == 0 ||
	    strncmp(http_shtml, ptr, 6) == 0) {
//printf("http_html\n");
    PSOCK_SEND_STR(&s->sout, http_content_type_html);
  } else if(strncmp(http_css, ptr, 4) == 0) {
    PSOCK_SEND_STR(&s->sout, http_content_type_css);
  } else if(strncmp(http_png, ptr, 4) == 0) {
    PSOCK_SEND_STR(&s->sout, http_content_type_png);
  } else if(strncmp(http_gif, ptr, 4) == 0) {
    PSOCK_SEND_STR(&s->sout, http_content_type_gif);
  } else if(strncmp(http_jpg, ptr, 4) == 0) {
    PSOCK_SEND_STR(&s->sout, http_content_type_jpg);
  } else {
//printf("else\n");
    PSOCK_SEND_STR(&s->sout, http_content_type_plain);
  }
  PSOCK_END(&s->sout);
}


struct fwimage_trailer {
	uint32_t magic;
	uint32_t crc32;
	uint8_t type;
	uint8_t __pad[3];
	uint32_t size;
};

#define FWIMAGE_MAGIC		0x46577830 /* FWx0 */


static int check_image(u_char * load_addr,u_char  nand_offset,unsigned long  size)
{
	struct fwimage_trailer tr;
	unsigned long tr_offset = 0;
	u_char outbuf[16]={0};
	unsigned long ulImage_len = 0;

	if(load_addr == NULL )
	{
		return 0;
	}
 	
	tr_offset = size-sizeof(struct fwimage_trailer);
	
	memcpy(&tr , &load_addr[tr_offset] ,sizeof(struct fwimage_trailer));

	if( htonl(tr.magic) != FWIMAGE_MAGIC )
	{
		printf("\n tr magic is error. upgrade fail! \n" );
		return 0;
	}
	
	ulImage_len = size - htonl(tr.size);
	
	printf("\n ulImage_len is : [%X]\n" ,  ulImage_len );
	
	md5(load_addr, ulImage_len , &outbuf[0]);
	
	printf("\nDIR-X3260 md5 : [%x:%x:%x:%x:%x:%x:%x:%x:%x:%x:%x:%x:%x:%x:%x:%x] \n" ,  
		outbuf[0] , outbuf[1] , outbuf[2] , outbuf[3] , outbuf[4] , outbuf[5] , outbuf[6] , outbuf[7] , 
		outbuf[8] , outbuf[9] , outbuf[10] , outbuf[11] , outbuf[12] , outbuf[13] , outbuf[14] , outbuf[15]  );

	if(size > 0x1440000)
	{
		if(!strncmp(&load_addr[0x1440022] , "DIR-X3260", strlen("DIR-X3260")))
		{
			printf("DEVICE Name is : %c%c%c%c%c%c%c%c%c \n" , load_addr[0x1440022], load_addr[0x1440023], load_addr[0x1440024]
				, load_addr[0x1440025], load_addr[0x1440026], load_addr[0x1440027], load_addr[0x1440028], load_addr[0x1440029], load_addr[0x144002A]);
			return 1;
		}
	
	}else if((size > 0x1000000) && (!strncmp(&load_addr[size-283] , "DIR-X3260" , strlen("DIR-X3260"))))
	{
		printf("DEVICE name is : %c%c%c%c%c%c%c%c%c \n" , load_addr[size-283], load_addr[size-282], load_addr[size-281], load_addr[size-280]
			, load_addr[size-279], load_addr[size-278], load_addr[size-277], load_addr[size-276]);
		return 1;
	}
	
	printf("\n Unknown software. upgrade fail! \n" );
	return 0;
}

/*---------------------------------------------------------------------------*/
static
PT_THREAD(handle_output(struct httpd_state *s))
{
  char *ptr, *argv[2], addr[11];
  static unsigned long length = 0;
  unsigned long e_end;
  int ret = 1;
  int get_addr_boundary(ulong *);
  PT_BEGIN(&s->outputpt);

	if(strncmp(s->filename, http_upload_cgi, sizeof(http_upload_cgi)) == 0) {
		

		length = simple_strtoul(content_boundary, NULL, 16);
		length -= CFG_HTTP_DL_ADDR;
		ret = check_image((u_char *)CFG_HTTP_DL_ADDR, CONFIG_NAND_LINUX_OFFSET, length);
		if(ret)
		{
			httpd_fs_open(http_success_html, &s->file);
			strcpy(s->filename, http_success_html);
			PT_WAIT_THREAD(&s->outputpt,send_headers(s,http_header_200));
			PT_WAIT_THREAD(&s->outputpt,send_file(s));
#if defined (CONFIG_MTK_MTD_NAND)
			printf("CONFIG_MTK_MTD_NAND ranand_erase_write:load_addr=0x%x,nand_offset=0x%x,length=0x%x\n",CFG_HTTP_DL_ADDR,CONFIG_NAND_LINUX_OFFSET,length);
			ranand_erase_write((u_char *)CFG_HTTP_DL_ADDR, CONFIG_NAND_LINUX_OFFSET, length);
#endif
		}
		else
		{
			httpd_fs_open(http_fail_html, &s->file);
			strcpy(s->filename, http_fail_html);
			PT_WAIT_THREAD(&s->outputpt,send_headers(s,http_header_200));
			PT_WAIT_THREAD(&s->outputpt,send_file(s));
		}
		finish = 1;
		
	} 
	else if(!httpd_fs_open(s->filename, &s->file)) {
		httpd_fs_open(http_404_html, &s->file);
		strcpy(s->filename, http_404_html);
		PT_WAIT_THREAD(&s->outputpt,send_headers(s,http_header_404));
		PT_WAIT_THREAD(&s->outputpt,send_file(s));
	} 
	else {
		PT_WAIT_THREAD(&s->outputpt,send_headers(s,http_header_200));
		ptr = strchr(s->filename, ISO_period);
		if(ptr != NULL && strncmp(ptr, http_shtml, 6) == 0) {
			PT_INIT(&s->scriptpt);
			PT_WAIT_THREAD(&s->outputpt, handle_script(s));
		} else {
			PT_WAIT_THREAD(&s->outputpt,
			send_file(s));
		}
  	}
	PSOCK_CLOSE(&s->sout);
	PT_END(&s->outputpt);
}
/*---------------------------------------------------------------------------*/
static
PT_THREAD(handle_input(struct httpd_state *s))
{
	if(s->filename !=NULL)
		PSOCK_BEGIN(&s->sin);
	
	PSOCK_READTO(&s->sin, ISO_space);

	if(strncmp(s->inputbuf, http_get, 4) != 0 &&
		strncmp(s->inputbuf, http_post, 5) != 0) {
		PSOCK_CLOSE_EXIT(&s->sin);
	}
	PSOCK_READTO(&s->sin, ISO_space);

	if(s->inputbuf[0] != ISO_slash) {
		PSOCK_CLOSE_EXIT(&s->sin);
	}

	if(s->inputbuf[1] == ISO_space) {
		strncpy(s->filename, http_index_html, sizeof(s->filename));
	} else {
		s->inputbuf[PSOCK_DATALEN(&s->sin) - 1] = 0;
		strncpy(s->filename, &s->inputbuf[0], sizeof(s->filename));
	}

	/*  httpd_log_file(uip_conn->ripaddr, s->filename);*/

  if(strncmp(s->inputbuf, http_upload_cgi, sizeof(http_upload_cgi)) == 0) {
    while(1) {
      PSOCK_READTO(&s->sin, ISO_nl);
      if(PSOCK_DATALEN(&s->sin) == 2 && s->inputbuf[0] == ISO_cr && s->inputbuf[1] == ISO_nl)
        break;
    }

    PSOCK_READTO(&s->sin, ISO_nl);
    s->inputbuf[PSOCK_DATALEN(&s->sin) - 2] = 0;
    strcpy(content_boundary, s->inputbuf);

    while(1) {
      PSOCK_READTO(&s->sin, ISO_nl);
      if(PSOCK_DATALEN(&s->sin) == 2 && s->inputbuf[0] == ISO_cr &&  s->inputbuf[1] == ISO_nl)
        break;
    }

    PSOCK_READBUF(&s->sin);
    s->state = STATE_OUTPUT;
  }
  else{
    s->state = STATE_OUTPUT;

    while(1) {
      PSOCK_READTO(&s->sin, ISO_nl);
      if(strncmp(s->inputbuf, http_referer, 8) == 0) {
        s->inputbuf[PSOCK_DATALEN(&s->sin) - 2] = 0;
        /*      httpd_log(&s->inputbuf[9]);*/
      }
    }
  }
  
  PSOCK_END(&s->sin);
}
/*---------------------------------------------------------------------------*/
static void
handle_connection(struct httpd_state *s)
{
	handle_input(s);
	if(s->state == STATE_OUTPUT) {
		handle_output(s);
	}
}
/*---------------------------------------------------------------------------*/
void
httpd_appcall(void)
{
	struct httpd_state *s = (struct httpd_state *)&(uip_conn->appstate);

	if(uip_closed() || uip_aborted() || uip_timedout()) {
	} 
	else if(uip_connected()) {
		PSOCK_INIT(&s->sin, s->inputbuf, sizeof(s->inputbuf) - 1);
		PSOCK_INIT(&s->sout, s->inputbuf, sizeof(s->inputbuf) - 1);
		PT_INIT(&s->outputpt);
		s->state = STATE_WAITING;
		/*    timer_set(&s->timer, CLOCK_SECOND * 100);*/
		s->timer = 0;
		handle_connection(s);
	} else if(s != NULL) {
		if(uip_poll()) {
			++s->timer;
			if(s->timer >= 20) {
				uip_abort();
			}
		} else {
			s->timer = 0;
		}
		handle_connection(s);
	} else {
		uip_abort();
	}
}
/*---------------------------------------------------------------------------*/
/**
 * \brief      Initialize the web server
 *
 *             This function initializes the web server and should be
 *             called at system boot-up.
 */
void
httpd_init(void)
{
  uip_listen(HTONS(80));
}
/*---------------------------------------------------------------------------*/
/** @} */
