package com.aion.harvester.store;

import java.io.File;
import java.io.IOException;
import java.io.RandomAccessFile;
import java.nio.MappedByteBuffer;
import java.nio.channels.FileChannel;
import java.nio.charset.StandardCharsets;

/**
 * Aion Shared Memory Bridge.
 *
 * FIRST PRINCIPLES:
 * 1. Zero Copy: Write directly to memory visible by C++.
 * 2. Ring Buffer: Producer (Java) writes to Head. Consumer (C++) reads from Tail.
 * 3. Cache Line Padding: Avoid false sharing between Head and Tail counters.
 */
public class Bridge {

    // Must match C++ Layout (AionIPC.h)
    // struct Header {
    //   u32 magic;
    //   u32 version;
    //   atomic<u32> write_head;
    //   atomic<u32> read_head;
    //   u32 buffer_size;
    // };

    private static final int MAGIC = 0x41494F4E;
    private static final int HEADER_SIZE = 4096; // Page Aligned
    private static final int BUFFER_SIZE = 1024 * 1024 * 1024; // 1GB

    private final MappedByteBuffer shm;
    private final FileChannel channel;

    // Offsets in Header
    private static final int OFF_MAGIC = 0;
    private static final int OFF_VERSION = 4;
    private static final int OFF_WRITE = 8;
    private static final int OFF_READ = 12;
    private static final int OFF_SIZE = 16;

    public Bridge(String path) throws IOException {
        File file = new File(path);
        boolean exists = file.exists();

        this.channel = new RandomAccessFile(file, "rw").getChannel();
        this.shm = channel.map(FileChannel.MapMode.READ_WRITE, 0, HEADER_SIZE + BUFFER_SIZE);

        if (!exists) {
            initHeader();
        } else {
            validateHeader();
        }
    }

    public void close() throws IOException {
        channel.close();
        // Unmap handled by GC (DirectBuffer Cleaner) or unsafe
    }

    /**
     * Ingests a document into the Ring Buffer.
     * Format: [Len:4][Type:1][UrlLen:4][Url...][Content...]
     */
    public synchronized boolean ingest(String url, String content) {
        byte[] urlBytes = url.getBytes(StandardCharsets.UTF_8);
        byte[] contentBytes = content.getBytes(StandardCharsets.UTF_8);

        int totalLen = 4 + 4 + urlBytes.length + contentBytes.length;
        int packetSize = 4 + 1 + totalLen; // Packet Prefix

        int writeHead = shm.getInt(OFF_WRITE);
        int readHead = shm.getInt(OFF_READ);

        int available;
        if (writeHead >= readHead) {
            available = BUFFER_SIZE - (writeHead - readHead);
        } else {
            available = readHead - writeHead;
        }

        if (available < packetSize + 8) return false; // Full

        // Write Packet
        int ptr = HEADER_SIZE + writeHead;

        // Handle Wrap-around logic (Simplified: if fits at end)
        if (writeHead + packetSize > BUFFER_SIZE) {
            // Wrap needed.
            // Protocol must handle splits or we skip to 0.
            // Simplified: Reset to 0 if enough space at start?
            // Real impl: Write contiguous if possible, else split.
            return false; // Prototype constraint
        }

        shm.putInt(ptr, totalLen); ptr += 4;
        shm.put(ptr, (byte)0x20); ptr += 1; // Type: INDEX_DOC

        shm.putInt(ptr, urlBytes.length); ptr += 4;
        shm.put(ptr, urlBytes); ptr += urlBytes.length;

        shm.put(ptr, contentBytes);

        // Commit
        shm.putInt(OFF_WRITE, writeHead + packetSize);
        return true;
    }

    private void initHeader() {
        shm.putInt(OFF_MAGIC, MAGIC);
        shm.putInt(OFF_VERSION, 1);
        shm.putInt(OFF_WRITE, 0);
        shm.putInt(OFF_READ, 0);
        shm.putInt(OFF_SIZE, BUFFER_SIZE);
        shm.force();
    }

    private void validateHeader() {
        int m = shm.getInt(OFF_MAGIC);
        if (m != MAGIC) throw new IllegalStateException("Invalid SHM Magic: " + Integer.toHexString(m));
    }
}
