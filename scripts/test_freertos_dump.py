import struct
import unittest
from freertos_dump import layout, inspect
from decode_backtrace import ELF


class Tasks(unittest.TestCase):
    def test_saved_frames(self):
        symbols, types = layout(ELF)
        ram = bytearray(192*1024)

        def put(a, v):
            struct.pack_into("<I", ram, a-0x20000000, v)

        t, l, item = (types[k] for k in ("tskTaskControlBlock", "xLIST", "xLIST_ITEM"))
        lists, size = symbols["pxReadyTasksLists"]
        for off in range(0, size, l["size"]):
            end = lists + off + l["xListEnd"]
            put(end+item["pxNext"], end)
        for key in ("xDelayedTaskList1", "xDelayedTaskList2", "xSuspendedTaskList", "xTasksWaitingTermination"):
            if key in symbols:
                end = symbols[key][0]+l["xListEnd"]
                put(end+item["pxNext"], end)
        end = lists + l["xListEnd"]
        owner, stack = 0x20028000, 0x20029000
        node = owner+t["xStateListItem"]
        put(end+item["pxNext"], node)
        put(node+item["pxNext"], end)
        put(node+item["pvOwner"], owner)
        put(owner+t["pxStack"], stack)
        put(owner+t["pxEndOfStack"], stack+1020)
        put(owner+t["pxTopOfStack"], stack)
        for fp in (False, True):
            put(stack+32, 0xffffffed if fp else 0xfffffffd)
            put(stack+36+24+(64 if fp else 0), 0x08001000)
            result = inspect(ram, symbols, types, {})
            self.assertFalse(result["warnings"])
            self.assertEqual(result["tasks"][0]["sp"], stack+(204 if fp else 68))
        put(node+item["pxNext"], node)
        self.assertTrue(inspect(ram, symbols, types, {})["warnings"])


if __name__ == "__main__":
    unittest.main()
