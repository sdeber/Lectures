(defun ntoh (buffer)
  (let ((length (array-total-size buffer)))
    (loop with result = 0
       for x across buffer
       and y = (* (1- length) 8) then (- y 8)
       do
       (setf (ldb (byte 8 y) result) x)
       finally (return result))))

(defun hton (num &optional (width 2))
  (loop with result = (make-array width :element-type '(unsigned-byte 8))
       for x from 0 below width
       and y = (* (1- width) 8) then (- y 8)
       do (setf (aref result x) (ldb (byte 8 y) num))
       finally (return result)))

(defun bytevector->bignum (v)
  "Little endian"
  (loop with result = 0
     for x across v
     and y = 0 then (+ y 8)
     do (setf  (ldb (byte 8 y) result) x)
     finally (return result)))

(defmacro with-socket ((socketname type protocol) &body body)
  `(let ((,socketname (make-instance
		       'sb-bsd-sockets:inet-socket
		       :type ,type :protocol ,protocol)))
     (unwind-protect (progn ,@body)
       (sb-bsd-sockets:socket-close ,socketname))))
  
(defmacro with-socket-stream ((streamname type protocol ip port) &body body)
  `(let ((sock (make-instance 'sb-bsd-sockets:inet-socket
			      :type ,type :protocol ,protocol)))
     (sb-bsd-sockets:socket-connect sock ,ip ,port)
     (let ((,streamname (sb-bsd-sockets:socket-make-stream
			 sock
			 :input t
			 :output t
			 :buffering :full
			 :element-type '(unsigned-byte 8))))
       (unwind-protect (progn ,@body)
	 (close stream)))))

(defun calculate-distance (key id)
  (mod (+ (bytevector->bignum id)
	  (1+ (loop with result = 0
		 for x across key
		 and y = 0 then (+ y 8)
		 do (setf (ldb (byte 8 y) result) (lognot x))
		 finally (return result))))
       (expt 2 160)))

(defun in-interval (lowerbound upperbound key)
  "This function is used to test wether a key should be stored in the node
whose id is upperbound, or a node with id KEY should be the direct predecessor
of the node with id UPPERBOUND. NOTE:distance is calculated clockwise."
  (let ((distance-to-lowerbound (calculate-distance key lowerbound))
	(distance-to-upperbound (calculate-distance key upperbound)))
    (if (< distance-to-upperbound distance-to-lowerbound)
	t
	nil)))

(defclass data-pool ()
  ((pool :accessor get-pool
	 :initform (make-hash-table :test #'equalp))
   (lock :accessor get-lock
	 :initform (sb-thread:make-mutex))
   (waitingqueue :accessor get-waiting-queue
		 :initform (sb-thread:make-waitqueue))))

(defmethod get-data ((pool data-pool) key)
  (sb-thread:with-mutex ((get-lock pool))
    (gethash key (get-pool pool))))

(defmethod write-data ((pool data-pool) key data)
  (sb-thread:with-mutex ((get-lock pool))
    (setf (gethash key (get-pool pool)) data)))

(defmethod remove-data ((pool data-pool) key)
  (sb-thread:with-mutex ((get-lock pool))
    (remhash key (get-pool pool))))

(defpackage :utility
  (:use :common-lisp)
  (:export "ntoh" "hton" "bytevector->bignum"
	   "with-socket" "calculate-distance" "in-interval"))