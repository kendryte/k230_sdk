/**
 * @file      pufs_pare.h
 * @brief     PUFsecurity header to support bare-metal build
 * @copyright 2020 PUFsecurity
 */
/* THIS SOFTWARE IS SUPPLIED BY PUFSECURITY ''AS IS'' AND ANY EXPRESS
 * OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE AUTHORS OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
 * BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
 * OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE. TO THE FULLEST
 * EXTENT ALLOWED BY LAW, PUFSECURITY'S TOTAL LIABILITY ON ALL CLAIMS IN
 * ANY WAY RELATED TO THIS SOFTWARE WILL NOT EXCEED THE AMOUNT OF FEES,
 * IF ANY, THAT YOU HAVE PAID DIRECTLY TO PUFSECURITY FOR THIS SOFTWARE.
 */

#ifndef __PUFS_BARE_H__
#define __PUFS_BARE_H__

#ifdef __cplusplus
extern "C"
{
#endif

#ifndef BAREMETAL
#include <err.h>
#include <errno.h>
#include <sys/mman.h>
#else
#include <rtthread.h>
#include <stdlib.h>
#define err(ret, ...)                                                          \
    do {                                                                       \
        rt_kprintf(__VA_ARGS__);                                               \
    } while (0)
#define errx(ret, ...)                              err(ret, __VA_ARGS__)
#define mmap(addr, length, prot, flags, fd, offset) (void *)(offset)
#define munmap(...)                                 0
#endif /* BAREMETAL */

#ifdef __cplusplus
} // closing brace for extern "C"
#endif

#endif /*__PUFS_BARE_H__*/
