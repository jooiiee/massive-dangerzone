/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 */

import React, { useState } from "react";
import { LandingPage } from "./components/LandingPage";
import { VideoRoom } from "./components/VideoRoom";

export default function App() {
  const [roomID, setRoomID] = useState<string | null>(null);
  const [userName, setUserName] = useState<string>("");

  const handleJoin = (id: string, name: string) => {
    setUserName(name);
    setRoomID(id);
  };

  const handleHangup = () => {
    setRoomID(null);
  };

  return (
    <div className="antialiased font-sans">
      {!roomID ? (
        <LandingPage onJoin={handleJoin} />
      ) : (
        <VideoRoom 
          roomID={roomID} 
          userName={userName} 
          onHangup={handleHangup} 
        />
      )}
    </div>
  );
}

