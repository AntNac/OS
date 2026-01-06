/*--

Copyright (c) Microsoft Corporation.  All rights reserved.

    THIS CODE AND INFORMATION IS PROVIDED "AS IS" WITHOUT WARRANTY OF ANY
    KIND, EITHER EXPRESSED OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
    IMPLIED WARRANTIES OF MERCHANTABILITY AND/OR FITNESS FOR A PARTICULAR
    PURPOSE.


Module Name:

    kbfiltr.c

Abstract: This is an upper device filter driver sample for PS/2 keyboard.
          (Abstract truncated for brevity)

Environment:

    Kernel mode only.

--*/

#include "kbfiltr.h"
#include <vhf.h>
#include <pshpack1.h> 
// Virtual mouse report
typedef struct _MY_MOUSE_REPORT {
    UCHAR Buttons; 
    CHAR  X;  
    CHAR  Y;   
} MY_MOUSE_REPORT, * PMY_MOUSE_REPORT;
#include <poppack.h>
VHFHANDLE g_VhfHandle = NULL;
#ifdef ALLOC_PRAGMA
#pragma alloc_text (INIT, DriverEntry)
#pragma alloc_text (PAGE, KbFilter_EvtDeviceAdd)
#pragma alloc_text (PAGE, KbFilter_EvtIoInternalDeviceControl)
#endif

ULONG InstanceNo = 0;


//Ceate report descriptor structure of virtual mouse
UCHAR G_DefaultMouseReportDescriptor[] = {
    0x05, 0x01,                    // USAGE_PAGE (Generic Desktop)
    0x09, 0x02,                    // USAGE (Mouse)
    0xa1, 0x01,                    // COLLECTION (Application)
    0x09, 0x01,                    //   USAGE (Pointer)
    0xa1, 0x00,                    //   COLLECTION (Physical)
    0x05, 0x09,                    //     USAGE_PAGE (Button)
    0x19, 0x01,                    //     USAGE_MINIMUM (Button 1)
    0x29, 0x03,                    //     USAGE_MAXIMUM (Button 3)
    0x15, 0x00,                    //     LOGICAL_MINIMUM (0)
    0x25, 0x01,                    //     LOGICAL_MAXIMUM (1)
    0x95, 0x03,                    //     REPORT_COUNT (3)
    0x75, 0x01,                    //     REPORT_SIZE (1)
    0x81, 0x02,                    //     INPUT (Data,Var,Abs)
    0x95, 0x01,                    //     REPORT_COUNT (1)
    0x75, 0x05,                    //     REPORT_SIZE (5)
    0x81, 0x03,                    //     INPUT (Cnst,Var,Abs)
    0x05, 0x01,                    //     USAGE_PAGE (Generic Desktop)
    0x09, 0x30,                    //     USAGE (X)
    0x09, 0x31,                    //     USAGE (Y)
    0x15, 0x81,                    //     LOGICAL_MINIMUM (-127)
    0x25, 0x7f,                    //     LOGICAL_MAXIMUM (127)
    0x75, 0x08,                    //     REPORT_SIZE (8)
    0x95, 0x02,                    //     REPORT_COUNT (2)
    0x81, 0x06,                    //     INPUT (Data,Var,Rel)
    0xc0,                          //   END_COLLECTION
    0xc0                           // END_COLLECTION
};

NTSTATUS
DriverEntry(
    IN PDRIVER_OBJECT  DriverObject,
    IN PUNICODE_STRING RegistryPath
)
{
    WDF_DRIVER_CONFIG               config;
    NTSTATUS                        status;

    DebugPrint(("Keyboard Filter Driver Sample - Driver Framework Edition.\n"));
    DebugPrint(("Built %s %s\n", __DATE__, __TIME__));

    WDF_DRIVER_CONFIG_INIT(
        &config,
        KbFilter_EvtDeviceAdd
    );

    status = WdfDriverCreate(DriverObject,
        RegistryPath,
        WDF_NO_OBJECT_ATTRIBUTES,
        &config,
        WDF_NO_HANDLE);
    if (!NT_SUCCESS(status)) {
        DebugPrint(("WdfDriverCreate failed with status 0x%x\n", status));
    }

    return status;
}

//
// WORKER FUNCTION: Tworzy mysz VHF w tle, nie dzia³a bo nie moge dac mohego filtra jako rodzica bo nie ma on enumeracji PnP
//
//VOID
//KbFilter_CreateVhfWorker(
//    IN WDFWORKITEM WorkItem
//)
//{
//    PWORKER_ITEM_CONTEXT context = GetWorkItemContext(WorkItem);
//    WDFDEVICE parentDevice = context->Device;
//    PDEVICE_EXTENSION filterExt = FilterGetData(parentDevice);
//    NTSTATUS status;
//    VHF_CONFIG vhfConfig;
//
//    PAGED_CODE();
//
//    DebugPrint(("KbFiltr: Worker startuje! Konfiguracja VHF podlaczana do Filtra...\n"));
//
//    RtlZeroMemory(&vhfConfig, sizeof(VHF_CONFIG));
//
//    VHF_CONFIG_INIT(&vhfConfig,
//        WdfDeviceWdmGetDeviceObject(parentDevice), 
//        sizeof(G_DefaultMouseReportDescriptor),
//        (PUCHAR)G_DefaultMouseReportDescriptor);
//
//    vhfConfig.VendorID = 0xFF00;
//    vhfConfig.ProductID = 0x0001;
//    vhfConfig.VersionNumber = 0x0001;
//
//    DebugPrint(("KbFiltr: Próba VhfCreate na urzadzeniu filtra...\n"));
//
//    status = VhfCreate(&vhfConfig, &filterExt->VhfHandle);
//
//    if (!NT_SUCCESS(status)) {
//        DebugPrint(("KbFiltr: [FATAL] VhfCreate Failed: 0x%x\n", status));
//    }
//    else {
//        g_VhfHandle = filterExt->VhfHandle;
//        DebugPrint(("KbFiltr: VhfCreate OK! Handle=%p\n", g_VhfHandle));
//
//        status = VhfStart(filterExt->VhfHandle);
//        if (!NT_SUCCESS(status)) {
//            DebugPrint(("KbFiltr: VhfStart Failed: 0x%x\n", status));
//            VhfDelete(filterExt->VhfHandle, TRUE);
//        }
//        else {
//            DebugPrint(("KbFiltr: [SUKCES] Mysz VHF dziala i jest podpieta do klawiatury!\n"));
//        }
//    }
//
//    WdfObjectDelete(WorkItem);
//}

//tworzenie wlasnego child PDO tez nie dziala 

//VOID
//KbFilter_CreateVhfWorker(
//    IN WDFWORKITEM WorkItem
//)
//{
//    PWORKER_ITEM_CONTEXT context = GetWorkItemContext(WorkItem);
//    WDFDEVICE parentFilterDevice = context->Device;
//    PDEVICE_EXTENSION filterExt = FilterGetData(parentFilterDevice);
//    NTSTATUS status;
//    VHF_CONFIG vhfConfig;
//
//    PWDFDEVICE_INIT pInit = NULL;
//    WDFDEVICE hChildDevice = NULL;
//    WDF_OBJECT_ATTRIBUTES childAttributes;
//
//    DECLARE_CONST_UNICODE_STRING(deviceId, L"{A65C87F9-BE02-4ed9-92EC-012D416169FA}\\VhfMouse");
//    DECLARE_CONST_UNICODE_STRING(deviceDesc, L"KbFiltr Virtual Mouse");
//    DECLARE_CONST_UNICODE_STRING(hardwareId, L"HID\\VhfMouseGenerated");
//
//    PAGED_CODE();
//
//    DebugPrint(("KbFiltr: Worker startuje! Tworze Child PDO...\n"));
//
//    pInit = WdfPdoInitAllocate(parentFilterDevice);
//
//    if (pInit == NULL) {
//        DebugPrint(("KbFiltr: [FATAL] WdfPdoInitAllocate failed\n"));
//        WdfObjectDelete(WorkItem);
//        return;
//    }
//
//    status = WdfPdoInitAssignDeviceID(pInit, &deviceId);
//    if (!NT_SUCCESS(status)) goto ErrorCleanup;
//
//    status = WdfPdoInitAddHardwareID(pInit, &hardwareId);
//    if (!NT_SUCCESS(status)) goto ErrorCleanup;
//
//    status = WdfPdoInitAddDeviceText(pInit, &deviceDesc, &deviceDesc, 0x409);
//    if (!NT_SUCCESS(status)) goto ErrorCleanup;
//
//    status = WdfPdoInitAssignRawDevice(pInit, &GUID_DEVCLASS_MOUSE);
//    if (!NT_SUCCESS(status)) goto ErrorCleanup;
//
//    WDF_OBJECT_ATTRIBUTES_INIT(&childAttributes);
//
//    status = WdfDeviceCreate(&pInit, &childAttributes, &hChildDevice);
//    if (!NT_SUCCESS(status)) {
//        DebugPrint(("KbFiltr: [BLAD] WdfDeviceCreate failed: 0x%x\n", status));
//        WdfObjectDelete(WorkItem);
//        return;
//    }
//
//    DebugPrint(("KbFiltr: Child PDO (Mysz) utworzone! Handle=%p\n", hChildDevice));
//
//    RtlZeroMemory(&vhfConfig, sizeof(VHF_CONFIG));
//
//    VHF_CONFIG_INIT(&vhfConfig,
//        WdfDeviceWdmGetDeviceObject(hChildDevice),
//        sizeof(G_DefaultMouseReportDescriptor),
//        (PUCHAR)G_DefaultMouseReportDescriptor);
//
//    vhfConfig.VendorID = 0xFF00;
//    vhfConfig.ProductID = 0x0001;
//    vhfConfig.VersionNumber = 0x0001;
//
//    status = VhfCreate(&vhfConfig, &filterExt->VhfHandle);
//
//    if (!NT_SUCCESS(status)) {
//        DebugPrint(("KbFiltr: [FATAL] VhfCreate Failed: 0x%x\n", status));
//    }
//    else {
//        g_VhfHandle = filterExt->VhfHandle;
//        DebugPrint(("KbFiltr: VhfCreate OK! Starting VHF...\n"));
//
//        status = VhfStart(filterExt->VhfHandle);
//        if (!NT_SUCCESS(status)) {
//            DebugPrint(("KbFiltr: VhfStart Failed: 0x%x\n", status));
//            VhfDelete(filterExt->VhfHandle, TRUE);
//            g_VhfHandle = NULL;
//        }
//        else {
//            DebugPrint(("KbFiltr: [SUKCES] Mysz VHF dziala poprawnie!\n"));
//        }
//    }
//
//    WdfObjectDelete(WorkItem);
//    return;
//
//ErrorCleanup:
//    if (pInit) WdfDeviceInitFree(pInit);
//    WdfObjectDelete(WorkItem);
//}

//tworzenie virtualnej myszki koñczy siê tak samo STATUS_INVALID_PARAMETER 0xc000000d ERROR_INVALID_PARAMETER 87 0x57 jupi

NTSTATUS
KbFiltr_CreateVhfMouse(
    WDFDEVICE Device
)
{
    PWDFDEVICE_INIT             pInit = NULL;
    WDFDEVICE                   hChild = NULL;
    WDF_OBJECT_ATTRIBUTES       pdoAttributes;
    NTSTATUS                    status;
    PDEVICE_EXTENSION           devExt;
    VHF_CONFIG                  vhfConfig;

    DECLARE_CONST_UNICODE_STRING(deviceId, L"{A65C87F9-BE02-4ed9-92EC-012D416169FA}\\VhfMouse");
    DECLARE_CONST_UNICODE_STRING(hardwareId, L"HID\\VhfMouseGenerated");
    DECLARE_CONST_UNICODE_STRING(deviceDesc, L"KbFiltr Virtual Mouse");

    devExt = FilterGetData(Device);

    DebugPrint(("KbFiltr: Tworzenie Child PDO dla VHF (wewnatrz EvtDeviceAdd)...\n"));

    pInit = WdfPdoInitAllocate(Device);
    if (pInit == NULL) {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    status = WdfPdoInitAssignDeviceID(pInit, &deviceId);
    if (!NT_SUCCESS(status)) goto Cleanup;

    status = WdfPdoInitAddHardwareID(pInit, &hardwareId);
    if (!NT_SUCCESS(status)) goto Cleanup;

    status = WdfPdoInitAddDeviceText(pInit, &deviceDesc, &deviceDesc, 0x409);
    if (!NT_SUCCESS(status)) goto Cleanup;

    status = WdfPdoInitAssignRawDevice(pInit, &GUID_DEVCLASS_MOUSE);
    if (!NT_SUCCESS(status)) goto Cleanup;

    WDF_OBJECT_ATTRIBUTES_INIT(&pdoAttributes);

    status = WdfDeviceCreate(&pInit, &pdoAttributes, &hChild);
    if (!NT_SUCCESS(status)) {
        return status;
    }

    status = WdfFdoAddStaticChild(Device, hChild);
    if (!NT_SUCCESS(status)) {
        DebugPrint(("KbFiltr: WdfFdoAddStaticChild failed 0x%x\n", status));
        WdfObjectDelete(hChild);
        return status;
    }

    DebugPrint(("KbFiltr: Child PDO dodane do listy statycznej. Inicjalizacja VHF...\n"));

    RtlZeroMemory(&vhfConfig, sizeof(VHF_CONFIG));
    VHF_CONFIG_INIT(&vhfConfig,
        WdfDeviceWdmGetDeviceObject(hChild),
        sizeof(G_DefaultMouseReportDescriptor),
        (PUCHAR)G_DefaultMouseReportDescriptor);

    vhfConfig.VendorID = 0xFF00;
    vhfConfig.ProductID = 0x0001;

    status = VhfCreate(&vhfConfig, &devExt->VhfHandle);
    if (!NT_SUCCESS(status)) {
        DebugPrint(("KbFiltr: VhfCreate failed 0x%x\n", status));
        return status;
    }

    g_VhfHandle = devExt->VhfHandle;

    status = VhfStart(devExt->VhfHandle);
    if (!NT_SUCCESS(status)) {
        DebugPrint(("KbFiltr: VhfStart failed 0x%x\n", status));
        VhfDelete(devExt->VhfHandle, TRUE);
        return status;
    }

    DebugPrint(("KbFiltr: VHF Mysz uruchomiona pomyslnie!\n"));
    return STATUS_SUCCESS;

Cleanup:
    if (pInit) WdfDeviceInitFree(pInit);
    return status;
}

NTSTATUS
KbFilter_EvtDeviceAdd(
    IN WDFDRIVER        Driver,
    IN PWDFDEVICE_INIT  DeviceInit
)
{
    WDF_OBJECT_ATTRIBUTES   deviceAttributes;
    NTSTATUS                status;
    WDFDEVICE               hDevice;
    WDFQUEUE                hQueue;
    PDEVICE_EXTENSION       filterExt;
    WDF_IO_QUEUE_CONFIG     ioQueueConfig;

    UNREFERENCED_PARAMETER(Driver);

    PAGED_CODE();

    // 1. Konfiguracja Filtra
    WdfFdoInitSetFilter(DeviceInit);
    WdfDeviceInitSetDeviceType(DeviceInit, FILE_DEVICE_KEYBOARD);
    WDF_OBJECT_ATTRIBUTES_INIT_CONTEXT_TYPE(&deviceAttributes, DEVICE_EXTENSION);

    status = WdfDeviceCreate(&DeviceInit, &deviceAttributes, &hDevice);
    if (!NT_SUCCESS(status)) {
        DebugPrint(("KbFiltr: WdfDeviceCreate failed 0x%x\n", status));
        return status;
    }

    filterExt = FilterGetData(hDevice);

    // 2. Kolejki IO
    WDF_IO_QUEUE_CONFIG_INIT_DEFAULT_QUEUE(&ioQueueConfig, WdfIoQueueDispatchParallel);
    ioQueueConfig.EvtIoInternalDeviceControl = KbFilter_EvtIoInternalDeviceControl;

    status = WdfIoQueueCreate(hDevice, &ioQueueConfig, WDF_NO_OBJECT_ATTRIBUTES, WDF_NO_HANDLE);
    if (!NT_SUCCESS(status)) return status;

    WDF_IO_QUEUE_CONFIG_INIT(&ioQueueConfig, WdfIoQueueDispatchParallel);
    ioQueueConfig.EvtIoDeviceControl = KbFilter_EvtIoDeviceControlFromRawPdo;

    status = WdfIoQueueCreate(hDevice, &ioQueueConfig, WDF_NO_OBJECT_ATTRIBUTES, &hQueue);
    if (!NT_SUCCESS(status)) return status;
    filterExt->rawPdoQueue = hQueue;

    // 3. Tworzenie RawPdo (oryginalne z sampla)
    status = KbFiltr_CreateRawPdo(hDevice, ++InstanceNo);
    if (!NT_SUCCESS(status)) {
        DebugPrint(("KbFiltr: CreateRawPdo failed 0x%x\n", status));
        // Kontynuujemy, nawet jak rawpdo sie nie uda, to moze vhf zadziala
    }

    // 4. NOWOŒÆ: Tworzenie Myszki VHF (Synchronicznie!)
    // Nie uzywamy WorkItem, bo musimy zawolac WdfFdoAddStaticChild TERAZ.
    status = KbFiltr_CreateVhfMouse(hDevice);
    if (!NT_SUCCESS(status)) {
        DebugPrint(("KbFiltr: CreateVhfMouse failed 0x%x - Mysz nie bedzie dzialac\n", status));
        // Nie zwracamy b³êdu returnem, ¿eby klawiatura nadal dzia³a³a, nawet jak mysz padnie
    }

    return STATUS_SUCCESS;
}

VOID
KbFilter_EvtIoDeviceControlFromRawPdo(
    IN WDFQUEUE      Queue,
    IN WDFREQUEST    Request,
    IN size_t        OutputBufferLength,
    IN size_t        InputBufferLength,
    IN ULONG         IoControlCode
)
{
    NTSTATUS status = STATUS_SUCCESS;
    WDFDEVICE hDevice;
    WDFMEMORY outputMemory;
    PDEVICE_EXTENSION devExt;
    size_t bytesTransferred = 0;

    UNREFERENCED_PARAMETER(InputBufferLength);

    hDevice = WdfIoQueueGetDevice(Queue);
    devExt = FilterGetData(hDevice);

    switch (IoControlCode) {
    case IOCTL_KBFILTR_GET_KEYBOARD_ATTRIBUTES:

        if (OutputBufferLength < sizeof(KEYBOARD_ATTRIBUTES)) {
            status = STATUS_BUFFER_TOO_SMALL;
            break;
        }

        status = WdfRequestRetrieveOutputMemory(Request, &outputMemory);

        if (!NT_SUCCESS(status)) {
            DebugPrint(("WdfRequestRetrieveOutputMemory failed %x\n", status));
            break;
        }

        status = WdfMemoryCopyFromBuffer(outputMemory,
            0,
            &devExt->KeyboardAttributes,
            sizeof(KEYBOARD_ATTRIBUTES));

        if (!NT_SUCCESS(status)) {
            DebugPrint(("WdfMemoryCopyFromBuffer failed %x\n", status));
            break;
        }

        bytesTransferred = sizeof(KEYBOARD_ATTRIBUTES);
        break;
    default:
        status = STATUS_NOT_IMPLEMENTED;
        break;
    }

    WdfRequestCompleteWithInformation(Request, status, bytesTransferred);
    return;
}

VOID
KbFilter_EvtIoInternalDeviceControl(
    IN WDFQUEUE      Queue,
    IN WDFREQUEST    Request,
    IN size_t        OutputBufferLength,
    IN size_t        InputBufferLength,
    IN ULONG         IoControlCode
)
{
    PDEVICE_EXTENSION               devExt;
    PINTERNAL_I8042_HOOK_KEYBOARD   hookKeyboard = NULL;
    PCONNECT_DATA                   connectData = NULL;
    NTSTATUS                        status = STATUS_SUCCESS;
    size_t                          length;
    WDFDEVICE                       hDevice;
    BOOLEAN                         forwardWithCompletionRoutine = FALSE;
    WDFCONTEXT                      completionContext = WDF_NO_CONTEXT;
    WDF_REQUEST_SEND_OPTIONS        options;
    WDFMEMORY                       outputMemory;
    BOOLEAN                         ret = TRUE;

    UNREFERENCED_PARAMETER(OutputBufferLength);
    UNREFERENCED_PARAMETER(InputBufferLength);

    PAGED_CODE();

    hDevice = WdfIoQueueGetDevice(Queue);
    devExt = FilterGetData(hDevice);

    switch (IoControlCode) {

    case IOCTL_INTERNAL_KEYBOARD_CONNECT:
        //allowing only for one connection
        if (devExt->UpperConnectData.ClassService != NULL) {
            status = STATUS_SHARING_VIOLATION;
            break;
        }

        //Loading parametrs
        status = WdfRequestRetrieveInputBuffer(Request,
            sizeof(CONNECT_DATA),
            &connectData,
            &length);
        if (!NT_SUCCESS(status)) {
            DebugPrint(("WdfRequestRetrieveInputBuffer failed %x\n", status));
            break;
        }

        // Save te original function to be able to go back
        devExt->UpperConnectData = *connectData;

        // Changing original function with our (man in the midle)
        connectData->ClassDeviceObject = WdfDeviceWdmGetDeviceObject(hDevice);

#pragma warning(disable:4152) 
        connectData->ClassService = KbFilter_ServiceCallback;
#pragma warning(default:4152)
        break;

    case IOCTL_INTERNAL_KEYBOARD_DISCONNECT:
        status = STATUS_NOT_IMPLEMENTED;
        break;

    case IOCTL_INTERNAL_I8042_HOOK_KEYBOARD:
        status = WdfRequestRetrieveInputBuffer(Request,
            sizeof(INTERNAL_I8042_HOOK_KEYBOARD),
            &hookKeyboard,
            &length);
        if (!NT_SUCCESS(status)) {
            break;
        }

        devExt->UpperContext = hookKeyboard->Context;
        hookKeyboard->Context = (PVOID)devExt;

        if (hookKeyboard->InitializationRoutine) {
            devExt->UpperInitializationRoutine = hookKeyboard->InitializationRoutine;
        }
        hookKeyboard->InitializationRoutine = (PI8042_KEYBOARD_INITIALIZATION_ROUTINE)KbFilter_InitializationRoutine;

        if (hookKeyboard->IsrRoutine) {
            devExt->UpperIsrHook = hookKeyboard->IsrRoutine;
        }
        hookKeyboard->IsrRoutine = (PI8042_KEYBOARD_ISR)KbFilter_IsrHook;

        devExt->IsrWritePort = hookKeyboard->IsrWritePort;
        devExt->QueueKeyboardPacket = hookKeyboard->QueueKeyboardPacket;
        devExt->CallContext = hookKeyboard->CallContext;

        status = STATUS_SUCCESS;
        break;

    case IOCTL_KEYBOARD_QUERY_ATTRIBUTES:
        forwardWithCompletionRoutine = TRUE;
        completionContext = devExt;
        break;

    case IOCTL_KEYBOARD_QUERY_INDICATOR_TRANSLATION:
    case IOCTL_KEYBOARD_QUERY_INDICATORS:
    case IOCTL_KEYBOARD_SET_INDICATORS:
    case IOCTL_KEYBOARD_QUERY_TYPEMATIC:
    case IOCTL_KEYBOARD_SET_TYPEMATIC:
        break;
    }

    if (!NT_SUCCESS(status)) {
        WdfRequestComplete(Request, status);
        return;
    }

    if (forwardWithCompletionRoutine) {
        status = WdfRequestRetrieveOutputMemory(Request, &outputMemory);
        if (!NT_SUCCESS(status)) {
            WdfRequestComplete(Request, status);
            return;
        }

        status = WdfIoTargetFormatRequestForInternalIoctl(WdfDeviceGetIoTarget(hDevice),
            Request, IoControlCode, NULL, NULL, outputMemory, NULL);
        if (!NT_SUCCESS(status)) {
            WdfRequestComplete(Request, status);
            return;
        }

        WdfRequestSetCompletionRoutine(Request, KbFilterRequestCompletionRoutine, completionContext);

        ret = WdfRequestSend(Request, WdfDeviceGetIoTarget(hDevice), WDF_NO_SEND_OPTIONS);

        if (ret == FALSE) {
            status = WdfRequestGetStatus(Request);
            WdfRequestComplete(Request, status);
        }
    }
    else
    {
        WDF_REQUEST_SEND_OPTIONS_INIT(&options, WDF_REQUEST_SEND_OPTION_SEND_AND_FORGET);
        ret = WdfRequestSend(Request, WdfDeviceGetIoTarget(hDevice), &options);

        if (ret == FALSE) {
            status = WdfRequestGetStatus(Request);
            WdfRequestComplete(Request, status);
        }
    }
}

NTSTATUS
KbFilter_InitializationRoutine(
    IN PVOID                           InitializationContext,
    IN PVOID                           SynchFuncContext,
    IN PI8042_SYNCH_READ_PORT          ReadPort,
    IN PI8042_SYNCH_WRITE_PORT         WritePort,
    OUT PBOOLEAN                       TurnTranslationOn
)
{
    PDEVICE_EXTENSION   devExt;
    NTSTATUS            status = STATUS_SUCCESS;

    devExt = (PDEVICE_EXTENSION)InitializationContext;

    if (devExt->UpperInitializationRoutine) {
        status = (*devExt->UpperInitializationRoutine) (
            devExt->UpperContext,
            SynchFuncContext,
            ReadPort,
            WritePort,
            TurnTranslationOn
            );

        if (!NT_SUCCESS(status)) {
            return status;
        }
    }

    *TurnTranslationOn = TRUE;
    return status;
}

BOOLEAN
KbFilter_IsrHook(
    PVOID                  IsrContext,
    PKEYBOARD_INPUT_DATA   CurrentInput,
    POUTPUT_PACKET         CurrentOutput,
    UCHAR                  StatusByte,
    PUCHAR                 DataByte,
    PBOOLEAN               ContinueProcessing,
    PKEYBOARD_SCAN_STATE   ScanState
)
{
    PDEVICE_EXTENSION devExt;
    BOOLEAN           retVal = TRUE;

    devExt = (PDEVICE_EXTENSION)IsrContext;

    if (devExt->UpperIsrHook) {
        retVal = (*devExt->UpperIsrHook) (
            devExt->UpperContext,
            CurrentInput,
            CurrentOutput,
            StatusByte,
            DataByte,
            ContinueProcessing,
            ScanState
            );

        if (!retVal || !(*ContinueProcessing)) {
            return retVal;
        }
    }

    *ContinueProcessing = TRUE;
    return retVal;
}

VOID
KbFilter_ServiceCallback(
    IN PDEVICE_OBJECT  DeviceObject,
    IN PKEYBOARD_INPUT_DATA InputDataStart,
    IN PKEYBOARD_INPUT_DATA InputDataEnd,
    IN OUT PULONG InputDataConsumed
)
{
    PDEVICE_EXTENSION       devExt;
    WDFDEVICE               hDevice;
    PKEYBOARD_INPUT_DATA    current;
    PKEYBOARD_INPUT_DATA    nextGood;
    ULONG                   consumedByUpper = 0;

    const CHAR MOVEMENT_SPEED = 20;

    hDevice = WdfWdmDeviceGetWdfDeviceHandle(DeviceObject);
    devExt = FilterGetData(hDevice);
    nextGood = InputDataStart;

    for (current = InputDataStart; current < InputDataEnd; current++)
    {
        BOOLEAN dropThisKey = FALSE;
        MY_MOUSE_REPORT report;

        RtlZeroMemory(&report, sizeof(MY_MOUSE_REPORT));

        switch (current->MakeCode)
        {
        case 0x11: 
            report.Y = -MOVEMENT_SPEED; 
            dropThisKey = TRUE;
            break;

        case 0x1F: 
            report.Y = MOVEMENT_SPEED;  
            dropThisKey = TRUE;
            break;

        case 0x1E: 
            report.X = -MOVEMENT_SPEED;
            dropThisKey = TRUE;
            break;

        case 0x20: 
            report.X = MOVEMENT_SPEED;  
            dropThisKey = TRUE;
            break;

        default:
            dropThisKey = FALSE;
            break;
        }

        if (dropThisKey)
        {

            if (!(current->Flags & KEY_BREAK))
            {
                if (g_VhfHandle == NULL) {
                    DebugPrint(("KbFiltr: [BLAD] VhfHandle jest NULL! Mysz nie dziala.\n"));
                }
                else {
                    HID_XFER_PACKET packet;

                    packet.reportBuffer = (PUCHAR)&report;
                    packet.reportBufferLen = sizeof(MY_MOUSE_REPORT);
                    packet.reportId = 0;

                    NTSTATUS vhfStatus = VhfReadReportSubmit(g_VhfHandle, &packet);

                    if (!NT_SUCCESS(vhfStatus)) {
                        DebugPrint(("KbFiltr: [BLAD] VhfReadReportSubmit kod bledu: 0x%x\n", vhfStatus));
                    }
                }
            }
        }

        if (!dropThisKey)
        {
            if (current != nextGood) {
                *nextGood = *current;
            }
            nextGood++;
        }
    }

    if (InputDataStart < nextGood)
    {
        (*(PSERVICE_CALLBACK_ROUTINE)(ULONG_PTR)devExt->UpperConnectData.ClassService)(
            devExt->UpperConnectData.ClassDeviceObject,
            InputDataStart,
            nextGood,
            &consumedByUpper);
    }

    *InputDataConsumed = (ULONG)(InputDataEnd - InputDataStart);
}

VOID
KbFilterRequestCompletionRoutine(
    WDFREQUEST                  Request,
    WDFIOTARGET                 Target,
    PWDF_REQUEST_COMPLETION_PARAMS CompletionParams,
    WDFCONTEXT                  Context
)
{
    WDFMEMORY   buffer = CompletionParams->Parameters.Ioctl.Output.Buffer;
    NTSTATUS    status = CompletionParams->IoStatus.Status;

    UNREFERENCED_PARAMETER(Target);

    if (NT_SUCCESS(status) &&
        CompletionParams->Type == WdfRequestTypeDeviceControlInternal &&
        CompletionParams->Parameters.Ioctl.IoControlCode == IOCTL_KEYBOARD_QUERY_ATTRIBUTES) {

        if (CompletionParams->Parameters.Ioctl.Output.Length >= sizeof(KEYBOARD_ATTRIBUTES)) {

            status = WdfMemoryCopyToBuffer(buffer,
                CompletionParams->Parameters.Ioctl.Output.Offset,
                &((PDEVICE_EXTENSION)Context)->KeyboardAttributes,
                sizeof(KEYBOARD_ATTRIBUTES)
            );
        }
    }

    WdfRequestComplete(Request, status);

    return;
}