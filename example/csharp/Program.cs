namespace libncmdump_demo_cli
{
    internal class Program
    {
        static int Main(string[] args)
        {
            using (var track = new NeteaseCrypt(args.Length == 0 ? "test.ncm" : args[0]))
            {
                int result = track.Dump("");
                if (result != 0) return result;
                track.FixMetadata();
                return 0;
            }
        }
    }
}
