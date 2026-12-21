#include <nds.h>
#include <dswifi9.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <string.h>

#define PORT 4444

// UDP packets:
//  'C' r g b            -> fill top screen with a color
//  'P' row <512 bytes>  -> one row (256 px) of RGB555 with bit15 set

int main(void) {
    videoSetMode(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    int bg = bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    u16 *gfx = bgGetGfxPtr(bg);
    for (int i = 0; i < 256 * 256; i++) gfx[i] = RGB15(0, 0, 0) | BIT(15);

    consoleDemoInit();
    iprintf("DS Remote\nConnecting WiFi...\n");

    if (!Wifi_InitDefault(WFC_CONNECT)) {
        iprintf("WiFi failed.\nCheck WFC settings in\nDS settings.\n");
        while (1) swiWaitForVBlank();
    }

    struct in_addr ip = Wifi_GetIPInfo(NULL, NULL, NULL, NULL);
    iprintf("Connected!\nIP: %s\nPort: %d\n", inet_ntoa(ip), PORT);

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = INADDR_ANY;
    bind(sock, (struct sockaddr *)&addr, sizeof(addr));
        u8 buf[600];
    while (1) {
        int n = recvfrom(sock, buf, sizeof(buf), 0, NULL, NULL);
        if (n <= 0) continue;
        if (buf[0] == 'C' && n >= 4) {
            u16 c = RGB15(buf[1] >> 3, buf[2] >> 3, buf[3] >> 3) | BIT(15);
            for (int i = 0; i < 256 * 192; i++) gfx[i] = c;
        } else if (buf[0] == 'P' && n >= 514 && buf[1] < 192) {
            memcpy(gfx + buf[1] * 256, buf + 2, 512);
        }
    }
    u8 buf[600];
    while (1) {
        int n;
        while ((n = recvfrom(sock, buf, sizeof(buf), 0, NULL, NULL)) > 0) {
            if (buf[0] == 'C' && n >= 4) {
                u16 c = RGB15(buf[1] >> 3, buf[2] >> 3, buf[3] >> 3) | BIT(15);
                for (int i = 0; i < 256 * 192; i++) gfx[i] = c;
            } else if (buf[0] == 'P' && n >= 514 && buf[1] < 192) {
                memcpy(gfx + buf[1] * 256, buf + 2, 512);
            }
        }
        swiWaitForVBlank();
    }
    return 0;
}
