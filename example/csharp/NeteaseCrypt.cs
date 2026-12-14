using System;
using System.Runtime.InteropServices;
using System.Text;

namespace libncmdump_demo_cli
{
    sealed class NeteaseCrypt : IDisposable
    {
        private const string Library = "libncmdump.dll";
        private IntPtr handle;

        [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
        private static extern IntPtr CreateNeteaseCrypt(byte[] path);
        [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
        private static extern int Dump(IntPtr handle, byte[] folder);
        [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
        private static extern void FixMetadata(IntPtr handle);
        [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
        private static extern void DestroyNeteaseCrypt(IntPtr handle);

        private static byte[] Utf8(string path)
        {
            return Encoding.UTF8.GetBytes(path + "\0");
        }

        public NeteaseCrypt(string fileName)
        {
            handle = CreateNeteaseCrypt(Utf8(fileName));
            if (handle == IntPtr.Zero)
                throw new ArgumentException("Cannot open NCM file", "fileName");
        }

        public int Dump(string outputPath) { return Dump(handle, Utf8(outputPath)); }
        public void FixMetadata() { FixMetadata(handle); }
        public void Destroy() { Dispose(); }
        public void Dispose()
        {
            if (handle == IntPtr.Zero) return;
            DestroyNeteaseCrypt(handle);
            handle = IntPtr.Zero;
        }
    }
}
