import express from "express";
import { createServer } from "http";
import { Server } from "socket.io";
import path from "path";

async function startServer() {
  const app = express();
  const httpServer = createServer(app);
  const io = new Server(httpServer, {
    cors: {
      origin: "*",
      methods: ["GET", "POST"]
    }
  });

  // Cloud Run provides the port to listen on via $PORT (8080 by default)
  const PORT = Number(process.env.PORT) || 3000;

  // Simple Room and Signaling state
  interface User {
    userID: string;
    userName: string;
    socketID: string;
  }

  const rooms: Record<string, User[]> = {};
  const userIDToSocket: Record<string, string> = {};
  const socketToUserID: Record<string, string> = {};
  const userIDToName: Record<string, string> = {};
  const disconnectTimeouts: Record<string, NodeJS.Timeout> = {};

  io.on("connection", (socket) => {
    console.log("User connected:", socket.id);

    socket.on("join-room", (payload: { roomID: string; userName: string; userID?: string } | string) => {
      let roomID = "";
      let userName = "Kompis";
      let userID = socket.id; // fallback
      if (payload && typeof payload === "object") {
        roomID = payload.roomID;
        userName = payload.userName;
        userID = payload.userID || socket.id;
      } else if (typeof payload === "string") {
        roomID = payload;
      }

      if (!rooms[roomID]) {
        rooms[roomID] = [];
      }

      // Check if user is reconnecting
      const existingUserIndex = rooms[roomID].findIndex(u => u.userID === userID);
      
      if (existingUserIndex !== -1) {
        console.log(`User ${userID} (${userName}) is reconnecting to room ${roomID}`);
        
        // Clear grace period timeout if exists
        if (disconnectTimeouts[userID]) {
          clearTimeout(disconnectTimeouts[userID]);
          delete disconnectTimeouts[userID];
        }

        // Update active socket association
        rooms[roomID][existingUserIndex].socketID = socket.id;
        rooms[roomID][existingUserIndex].userName = userName;
      } else {
        // Limit to 5 participants
        if (rooms[roomID].length >= 5) {
          socket.emit("room-full");
          return;
        }

        console.log(`User ${userID} (${userName}) joining room ${roomID}`);
        rooms[roomID].push({ userID, userName, socketID: socket.id });
      }

      // Update maps
      userIDToSocket[userID] = socket.id;
      socketToUserID[socket.id] = userID;
      userIDToName[userID] = userName;

      socket.join(roomID);

      const otherUsers = rooms[roomID]
        .filter(u => u.userID !== userID)
        .map(u => ({
          userID: u.userID,
          userName: u.userName
        }));

      // Tell the joining user about other active users in the room
      socket.emit("all-users", otherUsers);

      // Tell everyone else that this user (re)joined, so a lost peer connection can be rebuilt
      socket.to(roomID).emit("user-joined", { userID, userName });
    });

    socket.on("relay-signal", (payload) => {
      const targetSocketID = userIDToSocket[payload.targetID];
      const senderUserID = socketToUserID[socket.id];
      if (targetSocketID && senderUserID) {
        io.to(targetSocketID).emit("relay-signal", {
          senderID: senderUserID,
          senderName: userIDToName[senderUserID] || "Kompis",
          signal: payload.signal,
        });
      }
    });

    socket.on("leave-room", () => {
      const userID = socketToUserID[socket.id];
      if (userID) {
        console.log(`User ${userID} manually left the room.`);
        if (disconnectTimeouts[userID]) {
          clearTimeout(disconnectTimeouts[userID]);
          delete disconnectTimeouts[userID];
        }
        delete userIDToName[userID];

        for (const roomID in rooms) {
          if (rooms[roomID].some(u => u.userID === userID)) {
            rooms[roomID] = rooms[roomID].filter(u => u.userID !== userID);
            socket.to(roomID).emit("user-disconnected", userID);
          }
        }
      }
    });

    socket.on("disconnect", () => {
      const userID = socketToUserID[socket.id];
      console.log(`Socket disconnected: ${socket.id} (User: ${userID})`);
      
      if (userID) {
        let userRoomID = "";
        for (const roomID in rooms) {
          if (rooms[roomID].some(u => u.userID === userID)) {
            userRoomID = roomID;
            break;
          }
        }

        delete socketToUserID[socket.id];

        // The user already reconnected on a new socket before this old one was cleaned up
        // (common when Cloud Run closes a connection at its request timeout), so keep them.
        if (userIDToSocket[userID] && userIDToSocket[userID] !== socket.id) {
          return;
        }
        delete userIDToSocket[userID];

        if (userRoomID) {
          // Trigger 15 seconds grace period
          if (disconnectTimeouts[userID]) {
            clearTimeout(disconnectTimeouts[userID]);
          }

          disconnectTimeouts[userID] = setTimeout(() => {
            console.log(`User ${userID} failed to reconnect within grace period. Removing permanently.`);
            delete disconnectTimeouts[userID];
            delete userIDToName[userID];

            if (rooms[userRoomID]) {
              rooms[userRoomID] = rooms[userRoomID].filter(u => u.userID !== userID);
              io.to(userRoomID).emit("user-disconnected", userID);
            }
          }, 15000); // 15 seconds grace period
        }
      }
    });
  });

  if (process.env.NODE_ENV !== "production") {
    // Only load Vite in development so the production bundle doesn't depend on it
    const { createServer: createViteServer } = await import("vite");
    const vite = await createViteServer({
      server: { middlewareMode: true },
      appType: "spa",
    });
    app.use(vite.middlewares);
  } else {
    const distPath = path.join(process.cwd(), "dist");
    app.use(express.static(distPath));
    app.get("*", (req, res) => {
      res.sendFile(path.join(distPath, "index.html"));
    });
  }

  httpServer.listen(PORT, "0.0.0.0", () => {
    console.log(`Server running at http://0.0.0.0:${PORT}`);
  });
}

startServer();
