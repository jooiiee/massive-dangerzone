import React, { useEffect, useRef, useState } from "react";
import io, { Socket } from "socket.io-client";
import Peer from "simple-peer";
import { Mic, MicOff, Video as VideoIcon, VideoOff, PhoneOff, Maximize2, Minimize2 } from "lucide-react";
import { motion, AnimatePresence } from "motion/react";

interface VideoRoomProps {
  roomID: string;
  userName: string;
  onHangup: () => void;
}

interface PeerObj {
  peerID: string;
  peer: Peer.Instance;
  userName?: string;
  stream?: MediaStream;
}

export const VideoRoom: React.FC<VideoRoomProps> = ({ roomID, userName, onHangup }) => {
  const [peers, setPeers] = useState<PeerObj[]>([]);
  const socket = useRef<Socket | null>(null);
  const userVideo = useRef<HTMLVideoElement>(null);
  const peersRef = useRef<PeerObj[]>([]);
  const [isMicOn, setIsMicOn] = useState(true);
  const [isVideoOn, setIsVideoOn] = useState(true);
  const [videoFitMode, setVideoFitMode] = useState<"cover" | "contain">("contain");
  const streamRef = useRef<MediaStream | null>(null);
  const userIDRef = useRef<string>(Math.random().toString(36).substring(2, 11) + Math.random().toString(36).substring(2, 11));

  const isMountedRef = useRef(false);
  // Users we know are in the room, kept in sync with the server's join/leave events
  const roomMembersRef = useRef<Set<string>>(new Set());

  // For each pair of users exactly one side sends the offer: the one with the smaller userID.
  // This keeps both sides from calling each other at the same time after a reconnect.
  const shouldInitiate = (otherID: string) => userIDRef.current < otherID;

  const hasLivePeer = (id: string) => {
    const peerObj = peersRef.current.find(p => p.peerID === id);
    return !!peerObj && !peerObj.peer.destroyed && peerObj.peer.connected;
  };

  const removePeer = (id: string) => {
    const peerObj = peersRef.current.find(p => p.peerID === id);
    peersRef.current = peersRef.current.filter(p => p.peerID !== id);
    setPeers((prev) => prev.filter(p => p.peerID !== id));
    if (peerObj) {
      try {
        peerObj.peer.destroy();
      } catch (e) {}
    }
  };

  const initializePeer = (targetID: string, peerUserName: string, isInitiator: boolean, stream: MediaStream) => {
    // Always start from a fresh connection; callers decide when a new one is needed
    removePeer(targetID);

    const peer = new Peer({
      initiator: isInitiator,
      trickle: false, // Set trickle to false to gather all candidates into SDP and avoid race conditions or drops on proxy/firewalls
      stream,
      config: {
        iceServers: [
          { urls: "stun:stun.l.google.com:19302" },
          { urls: "stun:stun1.l.google.com:19302" },
          { urls: "stun:stun2.l.google.com:19302" },
          { urls: "stun:stun3.l.google.com:19302" },
          { urls: "stun:stun4.l.google.com:19302" },
          { urls: "stun:global.stun.twilio.com:3478" }
        ]
      }
    });

    peer.on("signal", (signal) => {
      socket.current?.emit("relay-signal", {
        targetID,
        signal
      });
    });

    peer.on("stream", (remoteStream) => {
      console.log("Received remote stream for user", targetID, remoteStream);
      setPeers((prev) =>
        prev.map((p) => {
          if (p.peerID === targetID) {
            return { ...p, stream: remoteStream };
          }
          return p;
        })
      );
    });

    peer.on("error", (err) => {
      console.warn("Peer connection error with user:", targetID, err);
    });

    peer.on("close", () => {
      // Ignore peers we replaced or removed on purpose
      const current = peersRef.current.find(p => p.peerID === targetID);
      if (!current || current.peer !== peer) return;

      console.log("Peer connection lost with user:", targetID);
      removePeer(targetID);

      // If the other user is still in the room, rebuild the connection (only the initiating side does this)
      if (shouldInitiate(targetID)) {
        setTimeout(() => {
          if (!isMountedRef.current || !streamRef.current) return;
          if (!roomMembersRef.current.has(targetID) || peersRef.current.some(p => p.peerID === targetID)) return;
          initializePeer(targetID, peerUserName, true, streamRef.current);
        }, 2000);
      }
    });

    const newPeerObj: PeerObj = {
      peerID: targetID,
      peer,
      userName: peerUserName
    };

    peersRef.current.push(newPeerObj);
    setPeers((prev) => {
      const filtered = prev.filter(p => p.peerID !== targetID);
      return [...filtered, newPeerObj];
    });

    return peer;
  };

  useEffect(() => {
    let isMounted = true;
    isMountedRef.current = true;
    let localStream: MediaStream | null = null;
    let localSocket: Socket | null = null;

    const socketInstance = io("/");
    localSocket = socketInstance;
    socket.current = socketInstance;

    navigator.mediaDevices.getUserMedia({ video: true, audio: true })
      .then((stream) => {
        if (!isMounted) {
          stream.getTracks().forEach((track) => track.stop());
          socketInstance.disconnect();
          return;
        }

        localStream = stream;
        streamRef.current = stream;
        if (userVideo.current) {
          userVideo.current.srcObject = stream;
          userVideo.current.play().catch((err) => {
            console.warn("Error playing local video:", err);
          });
        }

        const joinRoom = () => {
          console.log("Socket connected, joining room with ID:", userIDRef.current);
          socketInstance.emit("join-room", {
            roomID,
            userName,
            userID: userIDRef.current
          });
        };

        // Emit on connect and auto-reconnect using persistent userID
        socketInstance.on("connect", joinRoom);

        // Sent to us on every (re)join. Keep connections that still work, so a socket
        // reconnect (e.g. Cloud Run's request timeout) doesn't interrupt the call.
        socketInstance.on("all-users", (users: { userID: string; userName: string }[]) => {
          if (!isMounted) return;
          roomMembersRef.current = new Set(users.map(u => u.userID));

          // Drop connections to users who left while we were disconnected
          peersRef.current
            .filter(p => !roomMembersRef.current.has(p.peerID))
            .forEach(p => removePeer(p.peerID));

          users.forEach((user) => {
            if (user.userID === userIDRef.current) return;
            if (hasLivePeer(user.userID)) return;
            // Otherwise the other user calls us when it gets "user-joined"
            if (shouldInitiate(user.userID)) {
              initializePeer(user.userID, user.userName, true, stream);
            }
          });
        });

        socketInstance.on("user-joined", (user: { userID: string; userName: string }) => {
          if (!isMounted || user.userID === userIDRef.current) return;
          roomMembersRef.current.add(user.userID);
          if (hasLivePeer(user.userID)) return;
          if (shouldInitiate(user.userID)) {
            initializePeer(user.userID, user.userName, true, stream);
          }
        });

        socketInstance.on("relay-signal", (payload: { senderID: string; senderName: string; signal: any }) => {
          if (!isMounted) return;
          const { senderID, senderName, signal } = payload;
          roomMembersRef.current.add(senderID);

          // An offer always means the other side started a new connection, so answer with a fresh peer
          let peerObj = peersRef.current.find((p) => p.peerID === senderID);
          if (signal?.type === "offer" || !peerObj || peerObj.peer.destroyed) {
            initializePeer(senderID, senderName, false, stream);
            peerObj = peersRef.current.find((p) => p.peerID === senderID);
          }

          if (peerObj && !peerObj.peer.destroyed) {
            try {
              peerObj.peer.signal(signal);
            } catch (err) {
              console.error("Error setting signal on peer:", err);
            }
          }
        });

        socketInstance.on("user-disconnected", (id: string) => {
          if (!isMounted) return;
          roomMembersRef.current.delete(id);
          removePeer(id);
        });

        socketInstance.on("room-full", () => {
          if (!isMounted) return;
          alert("Rummet är fullt (max 5 deltagare). Prova igen senare.");
          onHangup();
        });

        // The socket may already have connected while we waited for the camera
        if (socketInstance.connected) {
          joinRoom();
        }
      })
      .catch((err) => {
        console.error("Failed to access media devices:", err);
      });

    return () => {
      isMounted = false;
      isMountedRef.current = false;
      if (localStream) {
        localStream.getTracks().forEach((track) => track.stop());
      }
      if (localSocket) {
        localSocket.disconnect();
      }
      const oldPeers = peersRef.current;
      peersRef.current = [];
      oldPeers.forEach((p) => {
        try {
          p.peer.destroy();
        } catch (e) {}
      });
      roomMembersRef.current = new Set();
      setPeers([]);
    };
  }, [roomID]);

  const toggleMic = () => {
    if (streamRef.current) {
      streamRef.current.getAudioTracks().forEach((track) => {
        track.enabled = !track.enabled;
      });
      setIsMicOn(!isMicOn);
    }
  };

  const toggleVideo = () => {
    if (streamRef.current) {
      streamRef.current.getVideoTracks().forEach((track) => {
        track.enabled = !track.enabled;
      });
      setIsVideoOn(!isVideoOn);
    }
  };

  const handleHangup = () => {
    socket.current?.emit("leave-room");
    onHangup();
  };

  return (
    <div 
      className="flex flex-col h-screen h-dvh bg-cover bg-center bg-no-repeat text-white overflow-hidden relative"
      style={{ backgroundImage: `url('/fruitwebrtc_background.jpg')`, height: '100dvh' }}
    >
      {/* Ambient dark frosted-glass overlay to elevate readability of video feeds */}
      <div className="absolute inset-0 bg-black/50 backdrop-blur-md pointer-events-none" />

      <div className="relative flex flex-col h-full z-10">
        {/* Video Grid */}
        <div className={`flex-grow grid gap-4 p-4 min-h-0 min-w-0 ${
          peers.length === 0 ? "grid-cols-1" : 
          peers.length === 1 ? "grid-cols-1 md:grid-cols-2" : 
          peers.length === 2 ? "grid-cols-1 md:grid-cols-3" :
          "grid-cols-2 md:grid-cols-3"
        }`}>
          {/* Local Video */}
          <div className="relative bg-gray-900/40 rounded-3xl overflow-hidden border-4 border-white/20 ring-4 ring-white/10 shadow-2xl min-h-0 min-w-0 group">
            <video
              ref={userVideo}
              autoPlay
              playsInline
              muted
              className={`w-full h-full mirror transition-all duration-300 ${videoFitMode === "cover" ? "object-cover" : "object-contain bg-black/60"}`}
            />
            <div className="absolute bottom-4 left-4 bg-black/60 backdrop-blur-md px-4 py-2 rounded-xl text-xl font-bold flex items-center gap-2 z-10">
              <span className="w-3 h-3 bg-green-500 rounded-full animate-pulse" />
              {userName} (Du)
            </div>
            {!isVideoOn && (
              <div className="absolute inset-0 flex items-center justify-center bg-gray-950/80 backdrop-blur-sm">
                <VideoOff size={80} className="text-gray-500" />
              </div>
            )}
          </div>

          {/* Remote Videos */}
          {peers.map((peerObj) => (
            <RemoteVideo key={peerObj.peerID} stream={peerObj.stream} fitMode={videoFitMode} userName={peerObj.userName || "Kompis"} />
          ))}
        </div>

        {/* Controls */}
        <div className="bg-black/40 backdrop-blur-2xl p-4 sm:p-6 flex items-center justify-center gap-4 sm:gap-6 border-t border-white/10" id="call-controls">
          <button
            onClick={toggleMic}
            className={`p-4 sm:p-6 rounded-full transition-all active:scale-90 border-4 border-black/40 ${isMicOn ? 'bg-white text-black hover:bg-white/90' : 'bg-red-500 text-white hover:bg-red-600'}`}
            title={isMicOn ? "Stäng av ljud" : "Sätt på ljud"}
          >
            {isMicOn ? <Mic className="w-6 h-6 sm:w-10 sm:h-10" strokeWidth={2.5}/> : <MicOff className="w-6 h-6 sm:w-10 sm:h-10" strokeWidth={2.5}/>}
          </button>

          <button
            onClick={toggleVideo}
            className={`p-4 sm:p-6 rounded-full transition-all active:scale-90 border-4 border-black/40 ${isVideoOn ? 'bg-white text-black hover:bg-white/90' : 'bg-red-500 text-white hover:bg-red-600'}`}
            title={isVideoOn ? "Stäng av bild" : "Sätt på bild"}
          >
            {isVideoOn ? <VideoIcon className="w-6 h-6 sm:w-10 sm:h-10" strokeWidth={2.5}/> : <VideoOff className="w-6 h-6 sm:w-10 sm:h-10" strokeWidth={2.5}/>}
          </button>

          <button
            onClick={() => setVideoFitMode(videoFitMode === "contain" ? "cover" : "contain")}
            className="p-4 sm:p-6 rounded-full transition-all active:scale-90 border-4 border-black/40 bg-white text-black hover:bg-white/90"
            title={videoFitMode === "cover" ? "Visa hela bilden" : "Fyll skärmen"}
          >
            {videoFitMode === "cover" ? <Minimize2 className="w-6 h-6 sm:w-10 sm:h-10" strokeWidth={2.5} /> : <Maximize2 className="w-6 h-6 sm:w-10 sm:h-10" strokeWidth={2.5} />}
          </button>

          <button
            onClick={handleHangup}
            className="p-4 sm:p-6 rounded-full bg-red-600 text-white hover:bg-red-700 transition-all active:scale-90 border-4 border-black/40 shadow-lg"
            title="Lägg på"
          >
            <PhoneOff className="w-6 h-6 sm:w-10 sm:h-10" strokeWidth={2.5} />
          </button>
        </div>
      </div>

      <style>{`
        .mirror {
          transform: scaleX(-1);
        }
      `}</style>
    </div>
  );
};

interface RemoteVideoProps {
  stream?: MediaStream;
  fitMode: "cover" | "contain";
  userName: string;
}

const RemoteVideo: React.FC<RemoteVideoProps> = ({ stream, fitMode, userName }) => {
  const ref = useRef<HTMLVideoElement>(null);

  useEffect(() => {
    if (ref.current && stream) {
      ref.current.srcObject = stream;
      ref.current.play().catch((err) => {
        console.warn("Autoplay blocked or play failed on remote stream:", err);
      });
    }
  }, [stream]);

  return (
    <div className="relative bg-gray-900 rounded-3xl overflow-hidden border-4 border-white/20 shadow-2xl min-h-0 min-w-0 group">
      <video
        ref={ref}
        autoPlay
        playsInline
        className={`w-full h-full transition-all duration-300 ${fitMode === "cover" ? "object-cover" : "object-contain bg-black/95"}`}
      />
      <div className="absolute bottom-4 left-4 bg-black/60 backdrop-blur-md px-4 py-2 rounded-xl text-xl font-bold flex items-center gap-2 z-10">
         {userName}
      </div>
    </div>
  );
};

