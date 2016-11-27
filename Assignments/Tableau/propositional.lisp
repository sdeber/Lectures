(defun search-contradition (symbol path)
  (if (or (= symbol 0) (member (- symbol) path))
      t
      nil))

;;check-closed function searches the tree in depth first order if
;;the path can not be closed, otherwise it proceeds in a breath first
;;order. It exits as long as a open path is encountered.
(defun check-closed (path formula-list)
  (if (null formula-list)
      path ;;no proof,return the path that can not be closed.
      (loop with result = nil
	 for symbol in (car formula-list)
	 do (setf result
		  (if (search-contradition symbol path)
		      ;;find a contradition, branch closed.
		      nil
		      ;;no contradition found, expanding the tree
		      (check-closed (cons symbol path) (cdr formula-list))))
	 finally (return result))))

(defun tableau (formula-list)
  (loop for symbol in (car formula-list)
       collect (check-closed (list symbol) (cdr formula-list))))