using System;
using System.IO;
using System.Globalization;
using System.Security.Cryptography;
using BinaryAssetBuilder;
using BinaryAssetBuilder.Core;

namespace Uprising.BabProbe
{
    public abstract class ProbeBase : IAssetBuilderPlugin
    {
        private IAssetBuilderPlugin inner;
        private string mode = "P0";
        private string dumpDir;
        private static int sequence;
        private static bool TryGetHash(uint id, out uint oldHash, out uint ep1Hash)
        {
            switch (id)
            {
                case 0x3A6C5E8Eu: oldHash = 0x641AD32Eu; ep1Hash = 0xA0E237D8u; return true;
                case 0x94D4D96Eu: oldHash = 0x0CE6168Eu; ep1Hash = 0x27E8D984u; return true;
                case 0x942FFF2Du: oldHash = 0xCB8D0980u; ep1Hash = 0xCEB9FE36u; return true;
                default: oldHash = ep1Hash = 0; return false;
            }
        }
        private readonly string originalType;
        private readonly string name;
        private static readonly object logLock = new object();
        private static readonly string logPath = Path.Combine(
            AppDomain.CurrentDomain.BaseDirectory,
            "Uprising.BabProbe." +
            System.Diagnostics.Process.GetCurrentProcess().Id.ToString(
                CultureInfo.InvariantCulture) + ".log");

        protected ProbeBase(string name, string originalType)
        {
            this.name = name;
            this.originalType = originalType;
        }

        private void Log(string message)
        {
            lock (logLock)
            {
                try
                {
                    using (StreamWriter w = new StreamWriter(logPath, true))
                        w.WriteLine(DateTime.UtcNow.ToString("o",
                            CultureInfo.InvariantCulture) + " [" + name + "] " + message);
                }
                catch (Exception e)
                {
                    Console.Error.WriteLine("BAB probe log failure: " + e.Message);
                }
            }
        }

        private static string Hex(uint n)
        {
            return n.ToString("X8", CultureInfo.InvariantCulture);
        }

        private static string Describe(byte[] bytes)
        {
            if (bytes == null) return "null";
            using (SHA256 hash = SHA256.Create())
                return bytes.Length.ToString(CultureInfo.InvariantCulture)
                    + "B SHA256=" + BitConverter.ToString(hash.ComputeHash(bytes)).Replace("-", "");
        }

        public void Initialize(object configObject, TargetPlatform platform)
        {
            mode = Environment.GetEnvironmentVariable("UPRISING_BAB_MODE");
            if (String.IsNullOrEmpty(mode)) mode = "P0";
            if (mode != "P0" && mode != "P1-TYPE" && mode != "P1-PROCESS" && mode != "P1-ALL")
                throw new InvalidOperationException("Unknown probe mode: " + mode);
            if (mode != "P0" && platform != TargetPlatform.Win32)
                throw new InvalidOperationException("P1 supports Win32 only.");
            dumpDir = Environment.GetEnvironmentVariable("UPRISING_BAB_DUMP");
            if (!String.IsNullOrEmpty(dumpDir))
            {
                if (!Path.IsPathRooted(dumpDir))
                    throw new InvalidOperationException("UPRISING_BAB_DUMP must be absolute.");
                dumpDir = Path.Combine(Path.GetFullPath(dumpDir),
                    System.Diagnostics.Process.GetCurrentProcess().Id.ToString(CultureInfo.InvariantCulture));
                Directory.CreateDirectory(dumpDir);
            }
            Log("Initialize " + platform + " mode=" + mode + " original=" + originalType);
            inner = (IAssetBuilderPlugin)Activator.CreateInstance(
                Type.GetType(originalType, true));
            inner.Initialize(configObject, platform);
            Log("Initialize OK");
        }

        public void ReInitialize(object configObject, TargetPlatform platform)
        {
            if (mode != "P0" && platform != TargetPlatform.Win32)
                throw new InvalidOperationException("P1 supports Win32 only.");
            Log("ReInitialize " + platform + " mode=" + mode);
            inner.ReInitialize(configObject, platform);
        }

        public uint GetAllTypesHash()
        {
            uint result = inner.GetAllTypesHash();
            if (mode == "P1-ALL")
            {
                if (result != 0x54EEE764u)
                    throw new InvalidOperationException("Unexpected baseline AllTypesHash: " + Hex(result));
                Log("AllTypesHash override " + Hex(result) + " -> 5454A8E9");
                result = 0x5454A8E9u;
            }
            Log("GetAllTypesHash=" + Hex(result));
            return result;
        }

        public uint GetVersionNumber()
        {
            uint result = inner.GetVersionNumber();
            Log("GetVersionNumber=" + Hex(result));
            return result;
        }

        public ExtendedTypeInformation GetExtendedTypeInformation(uint typeId)
        {
            Log("GetExtendedTypeInformation begin TypeId=" + Hex(typeId));
            ExtendedTypeInformation info = inner.GetExtendedTypeInformation(typeId);
            if (info == null)
            {
                Log("GetExtendedTypeInformation result=null");
                return info;
            }
            Log("TypeName=" + info.TypeName + " TypeId=" + Hex(info.TypeId)
                + " TypeHash=" + Hex(info.TypeHash)
                + " ProcessingHash=" + Hex(info.ProcessingHash)
                + " Tokenized=" + info.Tokenized
                + " HasCustomData=" + info.HasCustomData);
            if (mode != "P0" && name == "Tokenizer")
            {
                uint oldHash, ep1Hash;
                if (TryGetHash(typeId, out oldHash, out ep1Hash))
                {
                    uint version = inner.GetVersionNumber();
                    if (version != 0x1004u || info.TypeId != typeId ||
                        info.TypeHash != oldHash || !info.Tokenized ||
                        info.ProcessingHash != unchecked(version + oldHash))
                        throw new InvalidOperationException("Unexpected Tokenizer type-info baseline: " + Hex(typeId));

                    // Return a separate object; do not mutate the inner plugin's metadata.
                    ExtendedTypeInformation replacement = new ExtendedTypeInformation();
                    replacement.TypeName = info.TypeName;
                    replacement.TypeId = info.TypeId;
                    replacement.TypeHash = ep1Hash;
                    replacement.ProcessingHash = mode == "P1-TYPE"
                        ? info.ProcessingHash : unchecked(version + ep1Hash);
                    replacement.Tokenized = info.Tokenized;
                    replacement.HasCustomData = info.HasCustomData;
                    replacement.UseBuildCache = info.UseBuildCache;
                    Log("P1 " + mode + " " + replacement.TypeName +
                        " TypeHash=" + Hex(replacement.TypeHash) +
                        " ProcessingHash=" + Hex(replacement.ProcessingHash));
                    return replacement;
                }
            }
            return info;
        }

        private void DumpInput(string stem, InstanceDeclaration instance)
        {
            if (instance.Node != null)
                File.WriteAllText(stem + ".xml", instance.Node.OuterXml);
            using (StreamWriter w = new StreamWriter(stem + ".references.tsv", false))
            {
                w.WriteLine("kind\tTypeID\tInstanceID\tTypeHash\tInstanceHash\tName");
                if (instance.ValidatedReferencedInstances != null)
                    foreach (InstanceHandle r in instance.ValidatedReferencedInstances)
                        w.WriteLine("validated\t" + Hex(r.TypeId) + "\t" + Hex(r.InstanceId) +
                            "\t" + Hex(r.TypeHash) + "\t" + Hex(r.InstanceHash) + "\t" + r.Name);
                if (instance.ReferencedInstances != null)
                    foreach (InstanceHandle r in instance.ReferencedInstances)
                        w.WriteLine("referenced\t" + Hex(r.TypeId) + "\t" + Hex(r.InstanceId) +
                            "\t" + Hex(r.TypeHash) + "\t" + Hex(r.InstanceHash) + "\t" + r.Name);
            }
        }

        private static void DumpBytes(string path, byte[] bytes)
        {
            if (bytes == null)
                File.WriteAllText(path + ".null", "null");
            else
                File.WriteAllBytes(path, bytes);
        }

        public AssetBuffer ProcessInstance(InstanceDeclaration instance)
        {
            InstanceHandle h = instance.Handle;
            string label = h.TypeName + ":" + h.InstanceName;
            Log("ProcessInstance begin " + label
                + " TypeId=" + Hex(h.TypeId) + " TypeHash=" + Hex(h.TypeHash)
                + " InstanceId=" + Hex(h.InstanceId)
                + " InstanceHash=" + Hex(h.InstanceHash));
            string stem = null;
            if (!String.IsNullOrEmpty(dumpDir))
            {
                stem = Path.Combine(dumpDir, name + "." + Hex(h.TypeId) + "." +
                    Hex(h.InstanceId) + "." +
                    System.Threading.Interlocked.Increment(ref sequence).ToString(CultureInfo.InvariantCulture));
                try { DumpInput(stem, instance); }
                catch (Exception e) { Log("Input dump failed " + e.ToString()); }
            }
            AssetBuffer result;
            try
            {
                result = inner.ProcessInstance(instance);
            }
            catch (Exception e)
            {
                Log("ProcessInstance failed " + label + " " + e.ToString());
                throw;
            }
            try
            {
                if (result == null)
                    Log("ProcessInstance result=null " + label);
                else
                    Log("ProcessInstance OK " + label
                        + " InstanceData=" + Describe(result.InstanceData)
                        + " RelocationData=" + Describe(result.RelocationData)
                        + " ImportsData=" + Describe(result.ImportsData));
            }
            catch (Exception e)
            {
                Log("Buffer diagnostics failed " + label + " " + e.Message);
            }
            if (stem != null && result != null)
            {
                try
                {
                    DumpBytes(stem + ".instance.bin", result.InstanceData);
                    DumpBytes(stem + ".relo.bin", result.RelocationData);
                    DumpBytes(stem + ".imp.bin", result.ImportsData);
                }
                catch (Exception e) { Log("Buffer dump failed " + e.ToString()); }
            }
            return result;
        }
    }

    public sealed class TokenizerProbe : ProbeBase
    {
        public TokenizerProbe() : base("Tokenizer",
            "BinaryAssetBuilder.Tokenizer.Plugin, BinaryAssetBuilder.Tokenizer") {}
    }

    public sealed class XmlCompilerProbe : ProbeBase
    {
        public XmlCompilerProbe() : base("XmlCompiler",
            "BinaryAssetBuilder.XmlCompiler.Plugin, BinaryAssetBuilder.XmlCompiler") {}
    }
}
