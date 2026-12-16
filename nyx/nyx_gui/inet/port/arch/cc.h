#ifndef LWIP_ARCH_CC_H
#define LWIP_ARCH_CC_H

void abort(void) __attribute__((noreturn));
unsigned int inet_rand(void);

#define LWIP_NO_UNISTD_H        1
#define LWIP_NO_CTYPE_H         1
#define LWIP_NO_INTTYPES_H      1
#define X8_F  "02x"
#define U16_F "u"
#define S16_F "d"
#define X16_F "x"
#define U32_F "u"
#define S32_F "d"
#define X32_F "x"
#define SZT_F "lu"
#define LWIP_PROVIDE_ERRNO      1
#define LWIP_PLATFORM_DIAG(x)   do {} while (0)
#define LWIP_PLATFORM_ASSERT(x) abort()
#define LWIP_RAND()             inet_rand()

#endif
