#ifndef _PUBLIC_H
#define _PUBLIC_H

#define IOCTL_INDEX             0x800

#define IOCTL_KBFILTR_GET_KEYBOARD_ATTRIBUTES CTL_CODE( FILE_DEVICE_KEYBOARD,   \
                                                        IOCTL_INDEX,    \
                                                        METHOD_BUFFERED,    \
                                                        FILE_READ_DATA)

typedef struct _MOUSE_CONFIG {
    USHORT TriggerScanCode;  // Scan code klawisza (np. 0x2C dla 'Z')
    CHAR   DeltaX;           // Przesuniêcie w poziomie
    CHAR   DeltaY;           // Przesuniêcie w pionie
    BOOLEAN Enable;          // Czy funkcja jest w³¹czona
} MOUSE_CONFIG, * PMOUSE_CONFIG;

#endif
